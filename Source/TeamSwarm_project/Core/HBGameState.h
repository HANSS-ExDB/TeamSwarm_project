// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "HBGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWaveChangedSignature, int32, NewWave);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnObjectiveHealthChangedSignature, float, CurrentHP, float, MaxHP);

UCLASS()
class TEAMSWARM_PROJECT_API AHBGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AHBGameState();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(ReplicatedUsing = OnRep_CurrentWave, BlueprintReadOnly, Category = "Horde")
	int32 CurrentWave = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Horde")
	int32 RemainingEnemies = 0;

	UPROPERTY(ReplicatedUsing = OnRep_ObjectiveHealth, BlueprintReadOnly, Category = "Objective")
	float ObjectiveHealth = 1000.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Objective")
	float MaxObjectiveHealth = 1000.0f;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnWaveChangedSignature OnWaveChanged;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnObjectiveHealthChangedSignature OnObjectiveHealthChanged;

protected:
	UFUNCTION()
	void OnRep_CurrentWave();

	UFUNCTION()
	void OnRep_ObjectiveHealth();
};
