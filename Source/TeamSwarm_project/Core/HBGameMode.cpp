#include "Core/HBGameMode.h"
#include "Core/HBGameState.h"
#include "Core/HBPlayerState.h"
#include "Core/HBCharacterBase.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY(LogHBCore);

AHBGameMode::AHBGameMode()
{
	GameStateClass = AHBGameState::StaticClass();
	PlayerStateClass = AHBPlayerState::StaticClass();
}

AHBGameState* AHBGameMode::GetHBGameState() const
{
	return GetGameState<AHBGameState>();
}

EHBMatchState AHBGameMode::GetMatchState() const
{
	const AHBGameState* GS = GetHBGameState();
	return GS ? GS->MatchState : EHBMatchState::WaitingToStart;
}

void AHBGameMode::InitGameState()
{
	Super::InitGameState();

	if (AHBGameState* GS = GetHBGameState())
	{
		GS->SetObjectiveHealth(ObjectiveMaxHealth, ObjectiveMaxHealth);
	}
	else
	{
		UE_LOG(LogHBCore, Warning, TEXT("GameState 가 AHBGameState 가 아닙니다 (%s). 매치 규칙이 동작하지 않습니다."),
			GameState ? *GameState->GetClass()->GetName() : TEXT("None"));
	}
}

// ---------------------------------------------------------------- 접속

void AHBGameMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);

	if (ErrorMessage.IsEmpty() && GetNumPlayers() >= MaxPlayers)
	{
		ErrorMessage = TEXT("Server is full");
		UE_LOG(LogHBCore, Log, TEXT("접속 거부: 인원 초과 (%d/%d)"), GetNumPlayers(), MaxPlayers);
	}
}

void AHBGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	UE_LOG(LogHBCore, Log, TEXT("접속: %s (%d/%d)"),
		NewPlayer && NewPlayer->PlayerState ? *NewPlayer->PlayerState->GetPlayerName() : TEXT("?"), GetNumPlayers(), MaxPlayers);

	TryScheduleMatchStart();
}

void AHBGameMode::Logout(AController* Exiting)
{
	ClearBleedOutTimer(Exiting);

	// 나가는 플레이어를 빼고, 남은 사람이 전부 행동 불가면 패배. 아무도 없으면 판정하지 않음
	CheckDefeatCondition(Exiting);

	Super::Logout(Exiting);
	UE_LOG(LogHBCore, Log, TEXT("퇴장. 남은 인원 %d"), GetNumPlayers());
}

// ---------------------------------------------------------------- 매치 흐름

void AHBGameMode::TryScheduleMatchStart()
{
	if (!bAutoStartMatch || GetMatchState() != EHBMatchState::WaitingToStart)
	{
		return;
	}
	if (GetNumPlayers() < MinPlayersToStart || GetWorldTimerManager().IsTimerActive(StartMatchTimer))
	{
		return;
	}

	if (StartMatchDelay <= 0.0f)
	{
		StartMatch();
		return;
	}
	GetWorldTimerManager().SetTimer(StartMatchTimer, this, &AHBGameMode::StartMatch, StartMatchDelay, false);
	UE_LOG(LogHBCore, Log, TEXT("%.1f초 후 매치 시작"), StartMatchDelay);
}

void AHBGameMode::StartMatch()
{
	AHBGameState* GS = GetHBGameState();
	if (!GS || GS->MatchState != EHBMatchState::WaitingToStart)
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(StartMatchTimer);

	GS->SetMatchState(EHBMatchState::InProgress);
	UE_LOG(LogHBCore, Log, TEXT("매치 시작 (인원 %d)"), GetNumPlayers());
	OnMatchStarted.Broadcast();
}

void AHBGameMode::EndMatch(bool bVictory)
{
	AHBGameState* GS = GetHBGameState();
	if (!GS || GS->MatchState != EHBMatchState::InProgress)
	{
		return;
	}

	for (TPair<TWeakObjectPtr<AController>, FTimerHandle>& Pair : BleedOutTimers)
	{
		GetWorldTimerManager().ClearTimer(Pair.Value);
	}
	BleedOutTimers.Empty();

	GS->SetMatchState(bVictory ? EHBMatchState::Victory : EHBMatchState::Defeat);
	UE_LOG(LogHBCore, Log, TEXT("매치 종료: %s"), bVictory ? TEXT("승리") : TEXT("패배"));
	OnMatchEnded.Broadcast(bVictory);
}

void AHBGameMode::NotifyAllWavesCompleted()
{
	EndMatch(true);
}

// ---------------------------------------------------------------- 웨이브 / 목표물

void AHBGameMode::StartWave(int32 WaveNumber)
{
	if (AHBGameState* GS = GetHBGameState())
	{
		GS->SetCurrentWave(WaveNumber);
	}
}

void AHBGameMode::DamageObjective(float DamageAmount)
{
	AHBGameState* GS = GetHBGameState();
	if (!GS || !GS->IsMatchInProgress() || DamageAmount <= 0.0f || GS->ObjectiveHealth <= 0.0f)
	{
		return;
	}

	GS->SetObjectiveHealth(GS->ObjectiveHealth - DamageAmount, GS->MaxObjectiveHealth);
	if (GS->ObjectiveHealth <= 0.0f)
	{
		OnObjectiveDestroyed();
	}
}

void AHBGameMode::OnObjectiveDestroyed_Implementation()
{
	UE_LOG(LogHBCore, Log, TEXT("목표물 파괴"));
	EndMatch(false);
}

// ---------------------------------------------------------------- 다운 / 소생 / 사망

void AHBGameMode::HandlePlayerHealthDepleted(AController* Victim, const FHordeDamageInfo& DamageInfo)
{
	AHBPlayerState* PS = Victim ? Victim->GetPlayerState<AHBPlayerState>() : nullptr;
	if (!PS || !PS->IsAlive())
	{
		return;
	}
	SetPlayerDowned(Victim);
}

void AHBGameMode::SetPlayerDowned(AController* Victim)
{
	AHBPlayerState* PS = Victim->GetPlayerState<AHBPlayerState>();
	const float Now = GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();

	PS->SetLifeState(EHBPlayerLifeState::Downed, Now + BleedOutDuration);
	UE_LOG(LogHBCore, Log, TEXT("%s 다운 (%.0f초 후 사망)"), *PS->GetPlayerName(), BleedOutDuration);

	FTimerHandle& Handle = BleedOutTimers.FindOrAdd(Victim);
	GetWorldTimerManager().SetTimer(Handle,
		FTimerDelegate::CreateUObject(this, &AHBGameMode::HandleBleedOut, TWeakObjectPtr<AController>(Victim)),
		BleedOutDuration, false);

	CheckDefeatCondition();
}

void AHBGameMode::HandleBleedOut(TWeakObjectPtr<AController> Victim)
{
	BleedOutTimers.Remove(Victim);

	AHBPlayerState* PS = Victim.IsValid() ? Victim->GetPlayerState<AHBPlayerState>() : nullptr;
	if (!PS || PS->LifeState != EHBPlayerLifeState::Downed)
	{
		return;
	}

	PS->SetLifeState(EHBPlayerLifeState::Dead);
	UE_LOG(LogHBCore, Log, TEXT("%s 사망 (소생 시간 초과)"), *PS->GetPlayerName());
	CheckDefeatCondition();
}

bool AHBGameMode::RevivePlayer(AController* Target, AController* Reviver)
{
	AHBPlayerState* PS = Target ? Target->GetPlayerState<AHBPlayerState>() : nullptr;
	if (!PS || PS->LifeState != EHBPlayerLifeState::Downed || GetMatchState() != EHBMatchState::InProgress)
	{
		return false;
	}

	ClearBleedOutTimer(Target);
	PS->SetLifeState(EHBPlayerLifeState::Alive);

	if (AHBCharacterBase* Character = Cast<AHBCharacterBase>(Target->GetPawn()))
	{
		Character->SetHealth(Character->MaxHealth * ReviveHealthRatio);
	}

	UE_LOG(LogHBCore, Log, TEXT("%s 소생 (by %s)"), *PS->GetPlayerName(),
		Reviver && Reviver->PlayerState ? *Reviver->PlayerState->GetPlayerName() : TEXT("-"));
	return true;
}

void AHBGameMode::RespawnDeadPlayers()
{
	if (GetMatchState() != EHBMatchState::InProgress)
	{
		return;
	}
	for (APlayerState* BasePS : GameState->PlayerArray)
	{
		AHBPlayerState* PS = Cast<AHBPlayerState>(BasePS);
		AController* Controller = PS ? PS->GetOwningController() : nullptr;
		if (!Controller || PS->LifeState != EHBPlayerLifeState::Dead)
		{
			continue;
		}

		if (APawn* OldPawn = Controller->GetPawn())
		{
			Controller->UnPossess();
			OldPawn->Destroy();
		}
		PS->SetLifeState(EHBPlayerLifeState::Alive);
		RestartPlayer(Controller);
		UE_LOG(LogHBCore, Log, TEXT("%s 리스폰"), *PS->GetPlayerName());
	}
}

void AHBGameMode::ClearBleedOutTimer(AController* Victim)
{
	if (FTimerHandle* Handle = BleedOutTimers.Find(Victim))
	{
		GetWorldTimerManager().ClearTimer(*Handle);
		BleedOutTimers.Remove(Victim);
	}
}

void AHBGameMode::CheckDefeatCondition(const AController* IgnoredController)
{
	if (GetMatchState() != EHBMatchState::InProgress || !GameState)
	{
		return;
	}

	int32 NumPlayers = 0;
	for (APlayerState* BasePS : GameState->PlayerArray)
	{
		const AHBPlayerState* PS = Cast<AHBPlayerState>(BasePS);
		if (!PS || PS->IsInactive() || (IgnoredController && PS->GetOwningController() == IgnoredController))
		{
			continue;
		}
		++NumPlayers;
		if (PS->IsAlive())
		{
			return;
		}
	}

	if (NumPlayers > 0)
	{
		UE_LOG(LogHBCore, Log, TEXT("전원 행동 불가"));
		EndMatch(false);
	}
}
