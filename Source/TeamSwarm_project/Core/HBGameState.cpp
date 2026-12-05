#include "Core/HBGameState.h"
#include "Net/UnrealNetwork.h"

AHBGameState::AHBGameState()
{
}

void AHBGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHBGameState, MatchState);
	DOREPLIFETIME(AHBGameState, CurrentWave);
	DOREPLIFETIME(AHBGameState, RemainingEnemies);
	DOREPLIFETIME(AHBGameState, ObjectiveHealth);
	DOREPLIFETIME(AHBGameState, MaxObjectiveHealth);
}

// 리슨 서버 호스트에서는 OnRep 이 자동 호출되지 않으므로 Set 함수에서 직접 호출한다.

void AHBGameState::SetMatchState(EHBMatchState NewState)
{
	if (!HasAuthority() || MatchState == NewState)
	{
		return;
	}
	MatchState = NewState;
	OnRep_MatchState();
}

void AHBGameState::SetCurrentWave(int32 NewWave)
{
	if (!HasAuthority() || CurrentWave == NewWave)
	{
		return;
	}
	CurrentWave = NewWave;
	OnRep_CurrentWave();
}

void AHBGameState::SetRemainingEnemies(int32 NewRemaining)
{
	NewRemaining = FMath::Max(0, NewRemaining);
	if (!HasAuthority() || RemainingEnemies == NewRemaining)
	{
		return;
	}
	RemainingEnemies = NewRemaining;
	OnRep_RemainingEnemies();
}

void AHBGameState::SetObjectiveHealth(float NewHealth, float NewMaxHealth)
{
	if (!HasAuthority())
	{
		return;
	}
	MaxObjectiveHealth = FMath::Max(1.0f, NewMaxHealth);
	ObjectiveHealth = FMath::Clamp(NewHealth, 0.0f, MaxObjectiveHealth);
	OnRep_ObjectiveHealth();
}

void AHBGameState::OnRep_MatchState()
{
	UE_LOG(LogHBCore, Log, TEXT("[%s] 매치 상태 -> %s"),
		HasAuthority() ? TEXT("Server") : TEXT("Client"), *UEnum::GetValueAsString(MatchState));
	OnMatchStateChanged.Broadcast(MatchState);
}

void AHBGameState::OnRep_CurrentWave()
{
	OnWaveChanged.Broadcast(CurrentWave);
}

void AHBGameState::OnRep_RemainingEnemies()
{
	OnRemainingEnemiesChanged.Broadcast(RemainingEnemies);
}

void AHBGameState::OnRep_ObjectiveHealth()
{
	OnObjectiveHealthChanged.Broadcast(ObjectiveHealth, MaxObjectiveHealth);
}
