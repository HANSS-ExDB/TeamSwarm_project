// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HBGameMode.generated.h"

UCLASS()
class TEAMSWARM_PROJECT_API AHBGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AHBGameMode();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Horde")
	void StartWave(int32 WaveNumber);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Objective")
	void DamageObjective(float DamageAmount);

	UFUNCTION(BlueprintImplementableEvent, Category = "Network")
	void SpawnAllyBotForEmptySlot();

protected:
	UFUNCTION(BlueprintNativeEvent, Category = "Objective")
	void OnObjectiveDestroyed();
};