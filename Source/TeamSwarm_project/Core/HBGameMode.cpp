// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/HBGameMode.h"
#include "Core/HBGameState.h"

AHBGameMode::AHBGameMode()
{
	GameStateClass = AHBGameState::StaticClass();
}

void AHBGameMode::StartWave(int32 WaveNumber)
{
	if (AHBGameState* HBState = GetGameState<AHBGameState>())
	{
		HBState->CurrentWave = WaveNumber;
		HBState->OnWaveChanged.Broadcast(WaveNumber);
	}
}

void AHBGameMode::DamageObjective(float DamageAmount)
{
	if (AHBGameState* HBState = GetGameState<AHBGameState>())
	{
		HBState->ObjectiveHealth = FMath::Max(0.0f, HBState->ObjectiveHealth - DamageAmount);
		HBState->OnObjectiveHealthChanged.Broadcast(HBState->ObjectiveHealth, HBState->MaxObjectiveHealth);

		if (HBState->ObjectiveHealth <= 0.0f)
		{
			OnObjectiveDestroyed();
		}
	}
}

void AHBGameMode::OnObjectiveDestroyed_Implementation()
{
}

