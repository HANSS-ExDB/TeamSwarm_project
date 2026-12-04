#include "Horde/HBWaveManager.h"
#include "Horde/HBHordePoolSubsystem.h"
#include "Horde/HBHordeSpawnPoint.h"
#include "Core/HBGameMode.h"
#include "Core/HBGameState.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "Net/UnrealNetwork.h"

DEFINE_LOG_CATEGORY_STATIC(LogHBWave, Log, All);

AHBWaveManager::AHBWaveManager()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(2.0f);
}

void AHBWaveManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHBWaveManager, WaveState);
	DOREPLIFETIME(AHBWaveManager, CurrentWaveNumber);
	DOREPLIFETIME(AHBWaveManager, PhaseEndServerTime);
}

void AHBWaveManager::BeginPlay()
{
	Super::BeginPlay();

	if (!HasAuthority())
	{
		return;
	}

	GatherSpawnPoints();

	if (UHBHordePoolSubsystem* Pool = GetPool())
	{
		Pool->OnActorReleased.AddDynamic(this, &AHBWaveManager::HandleEnemyReleased);
	}

	if (bAutoStart)
	{
		StartMatch();
	}
}

void AHBWaveManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearAllTimersForObject(this);
	Super::EndPlay(EndPlayReason);
}

// ---------------- 조작 ----------------

void AHBWaveManager::StartMatch()
{
	if (!HasAuthority())
	{
		return;
	}
	if (GetTotalWaves() == 0)
	{
		UE_LOG(LogHBWave, Warning, TEXT("[%s] WaveTable 이 비어 있어 매치를 시작할 수 없습니다."), *GetName());
		return;
	}
	StartWaveFromPrep(1);
}

void AHBWaveManager::StartWaveFromPrep(int32 WaveNumber)
{
	if (!HasAuthority())
	{
		return;
	}

	const FHBWaveRow* Row = GetWaveRow(WaveNumber);
	if (!Row)
	{
		UE_LOG(LogHBWave, Warning, TEXT("[%s] 웨이브 %d 데이터가 없습니다."), *GetName(), WaveNumber);
		return;
	}

	CurrentWaveNumber = WaveNumber;

	// 게임 규칙상의 웨이브 번호는 GameMode/GameState(Core) 에 반영
	if (AHBGameMode* GM = GetWorld()->GetAuthGameMode<AHBGameMode>())
	{
		GM->StartWave(WaveNumber);
	}

	if (bPrewarmPool)
	{
		if (UHBHordePoolSubsystem* Pool = GetPool())
		{
			TMap<UClass*, int32> CountByClass;
			for (const FHBWaveSpawnEntry& Entry : Row->Spawns)
			{
				if (Entry.EnemyClass)
				{
					CountByClass.FindOrAdd(Entry.EnemyClass.Get()) += Entry.Count;
				}
			}
			for (const TPair<UClass*, int32>& Pair : CountByClass)
			{
				Pool->Prewarm(Pair.Key, FMath::Min(Pair.Value, MaxConcurrentEnemies));
			}
		}
	}

	SetState(EHBWaveState::Prep, Row->PrepDuration);
	if (Row->PrepDuration > 0.0f)
	{
		GetWorldTimerManager().SetTimer(PhaseTimer, this, &AHBWaveManager::EnterCombat, Row->PrepDuration, false);
	}
	else
	{
		EnterCombat();
	}
}

void AHBWaveManager::SkipPrep()
{
	if (HasAuthority() && WaveState == EHBWaveState::Prep)
	{
		GetWorldTimerManager().ClearTimer(PhaseTimer);
		EnterCombat();
	}
}

void AHBWaveManager::StopMatch()
{
	if (!HasAuthority())
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(PhaseTimer);
	GetWorldTimerManager().ClearTimer(SpawnTimer);
	PendingSpawns.Reset();

	// ReleaseAll 이 HandleEnemyReleased 를 다시 부르므로 상태부터 Idle 로 바꾼다
	SetState(EHBWaveState::Idle, 0.0f);
	if (UHBHordePoolSubsystem* Pool = GetPool())
	{
		Pool->ReleaseAll();
	}
	AliveEnemies.Reset();
	UpdateGameState();
}

// ---------------- 진행 ----------------

void AHBWaveManager::SetState(EHBWaveState NewState, float Duration)
{
	WaveState = NewState;

	const AGameStateBase* GS = GetWorld()->GetGameState();
	const float Now = GS ? GS->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
	PhaseEndServerTime = Duration > 0.0f ? Now + Duration : 0.0f;

	UE_LOG(LogHBWave, Log, TEXT("Wave %d -> %s"), CurrentWaveNumber, *UEnum::GetValueAsString(NewState));
	OnWaveStateChanged.Broadcast(WaveState, CurrentWaveNumber);
}

void AHBWaveManager::EnterCombat()
{
	const FHBWaveRow* Row = GetWaveRow(CurrentWaveNumber);
	if (!Row)
	{
		return;
	}

	PendingSpawns.Reset();
	for (const FHBWaveSpawnEntry& Entry : Row->Spawns)
	{
		if (!Entry.EnemyClass)
		{
			continue;
		}
		for (int32 i = 0; i < Entry.Count; ++i)
		{
			PendingSpawns.Add({ Entry.EnemyClass, Entry.LaneTag });
		}
	}

	// 종류가 섞여 나오도록 셔플
	for (int32 i = PendingSpawns.Num() - 1; i > 0; --i)
	{
		PendingSpawns.Swap(i, FMath::RandRange(0, i));
	}

	SetState(EHBWaveState::Combat, 0.0f);
	UpdateGameState();

	SpawnBatch();
	GetWorldTimerManager().SetTimer(SpawnTimer, this, &AHBWaveManager::SpawnBatch, Row->SpawnInterval, true);
}

void AHBWaveManager::SpawnBatch()
{
	const FHBWaveRow* Row = GetWaveRow(CurrentWaveNumber);
	UHBHordePoolSubsystem* Pool = GetPool();
	if (!Row || !Pool || WaveState != EHBWaveState::Combat)
	{
		GetWorldTimerManager().ClearTimer(SpawnTimer);
		return;
	}

	int32 Budget = FMath::Min(Row->SpawnBatchSize, MaxConcurrentEnemies - AliveEnemies.Num());
	while (Budget > 0 && PendingSpawns.Num() > 0)
	{
		// 대기열 뒤에서 꺼낸다 (이미 셔플됨)
		const FHBPendingSpawn Pending = PendingSpawns.Pop(EAllowShrinking::No);

		AHBHordeSpawnPoint* Point = PickSpawnPoint(Pending.LaneTag);
		if (!Point)
		{
			UE_LOG(LogHBWave, Warning, TEXT("LaneTag '%s' 에 해당하는 스폰 포인트가 없습니다."), *Pending.LaneTag.ToString());
			continue;
		}

		if (AActor* Enemy = Pool->AcquireActor(Pending.EnemyClass, Point->GetRandomSpawnTransform()))
		{
			AliveEnemies.Add(Enemy);
			--Budget;
		}
	}

	if (PendingSpawns.Num() == 0)
	{
		GetWorldTimerManager().ClearTimer(SpawnTimer);
	}

	UpdateGameState();
	CheckWaveCleared();
}

void AHBWaveManager::HandleEnemyReleased(AActor* Actor)
{
	if (AliveEnemies.Remove(Actor) == 0)
	{
		return;
	}

	UpdateGameState();

	if (WaveState != EHBWaveState::Combat)
	{
		return;
	}

	// 동시 수 상한 때문에 멈춰 있던 대기열이 있으면 다시 스폰 시작
	if (PendingSpawns.Num() > 0 && !GetWorldTimerManager().IsTimerActive(SpawnTimer))
	{
		if (const FHBWaveRow* Row = GetWaveRow(CurrentWaveNumber))
		{
			GetWorldTimerManager().SetTimer(SpawnTimer, this, &AHBWaveManager::SpawnBatch, Row->SpawnInterval, true);
		}
	}

	CheckWaveCleared();
}

void AHBWaveManager::CheckWaveCleared()
{
	if (WaveState != EHBWaveState::Combat || PendingSpawns.Num() > 0 || AliveEnemies.Num() > 0)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(SpawnTimer);

	if (CurrentWaveNumber >= GetTotalWaves())
	{
		SetState(EHBWaveState::Completed, 0.0f);
		return;
	}

	SetState(EHBWaveState::Cleared, ClearedDuration);
	if (ClearedDuration > 0.0f)
	{
		GetWorldTimerManager().SetTimer(PhaseTimer, this, &AHBWaveManager::OnClearedFinished, ClearedDuration, false);
	}
	else
	{
		OnClearedFinished();
	}
}

void AHBWaveManager::OnClearedFinished()
{
	StartWaveFromPrep(CurrentWaveNumber + 1);
}

void AHBWaveManager::UpdateGameState()
{
	if (AHBGameState* GS = GetWorld()->GetGameState<AHBGameState>())
	{
		GS->RemainingEnemies = PendingSpawns.Num() + AliveEnemies.Num();
	}
}

// ---------------- 유틸 ----------------

void AHBWaveManager::GatherSpawnPoints()
{
	SpawnPoints.Reset();
	for (TActorIterator<AHBHordeSpawnPoint> It(GetWorld()); It; ++It)
	{
		SpawnPoints.Add(*It);
	}

	if (SpawnPoints.Num() == 0)
	{
		UE_LOG(LogHBWave, Warning, TEXT("[%s] 레벨에 AHBHordeSpawnPoint 가 없습니다."), *GetName());
	}
}

AHBHordeSpawnPoint* AHBWaveManager::PickSpawnPoint(FName LaneTag) const
{
	TArray<AHBHordeSpawnPoint*, TInlineAllocator<16>> Candidates;
	for (const TObjectPtr<AHBHordeSpawnPoint>& Point : SpawnPoints)
	{
		if (IsValid(Point) && Point->bEnabled && (LaneTag.IsNone() || Point->LaneTag == LaneTag))
		{
			Candidates.Add(Point.Get());
		}
	}
	return Candidates.Num() > 0 ? Candidates[FMath::RandRange(0, Candidates.Num() - 1)] : nullptr;
}

const FHBWaveRow* AHBWaveManager::GetWaveRow(int32 WaveNumber) const
{
	if (!WaveTable || WaveNumber < 1)
	{
		return nullptr;
	}

	const TArray<FName> RowNames = WaveTable->GetRowNames();
	if (!RowNames.IsValidIndex(WaveNumber - 1))
	{
		return nullptr;
	}
	return WaveTable->FindRow<FHBWaveRow>(RowNames[WaveNumber - 1], TEXT("HBWaveManager"));
}

int32 AHBWaveManager::GetTotalWaves() const
{
	return WaveTable ? WaveTable->GetRowNames().Num() : 0;
}

float AHBWaveManager::GetPhaseTimeRemaining() const
{
	if (PhaseEndServerTime <= 0.0f)
	{
		return -1.0f;
	}
	const AGameStateBase* GS = GetWorld()->GetGameState();
	const float Now = GS ? GS->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
	return FMath::Max(0.0f, PhaseEndServerTime - Now);
}

UHBHordePoolSubsystem* AHBWaveManager::GetPool() const
{
	return GetWorld() ? GetWorld()->GetSubsystem<UHBHordePoolSubsystem>() : nullptr;
}

void AHBWaveManager::OnRep_WaveState()
{
	OnWaveStateChanged.Broadcast(WaveState, CurrentWaveNumber);
}
