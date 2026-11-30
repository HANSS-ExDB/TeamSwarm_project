// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interfaces/Damageable.h"
#include "HBCharacterBase.generated.h"

UCLASS()
class TEAMSWARM_PROJECT_API AHBCharacterBase : public ACharacter, public IDamageable
{
	GENERATED_BODY()

public:
	AHBCharacterBase();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxHealth = 100.0f;

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Stats")
	float CurrentHealth = 100.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat")
	bool bIsAiming = false;

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SetAiming(bool bNewAiming);

	UFUNCTION(Server, Reliable)
	void Server_SetAiming(bool bNewAiming);

	virtual void ApplyHordeDamage_Implementation(const FHordeDamageInfo& DamageInfo) override;
};
