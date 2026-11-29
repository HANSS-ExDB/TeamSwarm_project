// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/HBGameState.h"
#include "Net/UnrealNetwork.h"

AHBGameState::AHBGameState()
{
}

void AHBGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHBGameState, CurrentWave);
	DOREPLIFETIME(AHBGameState, RemainingEnemies);
	DOREPLIFETIME(AHBGameState, ObjectiveHealth);
	DOREPLIFETIME(AHBGameState, MaxObjectiveHealth);
}

void AHBGameState::OnRep_CurrentWave()
{
	OnWaveChanged.Broadcast(CurrentWave);
}

void AHBGameState::OnRep_ObjectiveHealth()
{
	OnObjectiveHealthChanged.Broadcast(ObjectiveHealth, MaxObjectiveHealth);
}

