// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WeaponDataAsset.generated.h"

/**
 * 무기별 피해/관통/소음 수치를 정의하는 데이터 에셋.
 */
UCLASS(BlueprintType)
class TEAMSWARM_PROJECT_API UWeaponDataAsset : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    /** 부위 배율과 관통 감쇠를 적용하기 전, 몸통 기준 기본 피해량. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Damage", meta = (ClampMin = "0.0"))
    float BaseDamage = 25.0f;

    /** 한 발로 맞힐 수 있는 전체 대상 수 (첫 번째 대상 포함). */
    /** AR : 2발, SMG : 1발, SR : 4발 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Damage", meta = (ClampMin = "1"))
    int32 WeaponPenetration = 2;

    /**
     * 두 번째 대상부터 이전 대상 피해에 곱하는 감쇠율.
     * 예: 몸통 기본 피해 25 -> 첫 대상 25, 두 번째 대상 17.5.
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Damage", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PenetrationFalloff = 0.7f;

    /** 소음기 없이 발사했을 때 한 발당 발생하는 소음 수치. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Noise", meta = (ClampMin = "0.0"))
    float NoiseEmittedPerShot = 8.0f;
};
