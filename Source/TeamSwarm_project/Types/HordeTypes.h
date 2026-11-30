// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "HordeTypes.generated.h"

UENUM(BlueprintType)
enum class EHitZone : uint8
{
	Body	UMETA(DisplayName = "Body"),
	Head	UMETA(DisplayName = "Head"),
	Limb	UMETA(DisplayName = "Limb")
};

UENUM(BlueprintType)
enum class EStatusEffectType : uint8
{
	None		UMETA(DisplayName = "None"),
	Push		UMETA(DisplayName = "Push (밀치기)"),
	Burn		UMETA(DisplayName = "Burn (화상)"),
	Electric	UMETA(DisplayName = "Electric (전기)")
};

USTRUCT(BlueprintType)
struct FHordeDamageInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float BaseDamage = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EHitZone HitZone = EHitZone::Body;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EStatusEffectType StatusEffect = EStatusEffectType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsFriendlyFire = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AActor> DamageCauser = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AController> InstigatorController = nullptr;
};