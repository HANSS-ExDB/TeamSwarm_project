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

    /** 한 발로 맞힐 수 있는 최대 대상 수 (첫 번째 대상 포함). 무기별 데이터 에셋에서 설정. */
    /** 관통 대상 수(기획 초안): 권총 1, AR 2, SMG 1, 저격소총 3~4, 산탄총 3~4 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Damage", meta = (ClampMin = "1"))
    int32 WeaponPenetration = 2;

    /**
     * 두 번째 대상부터 기본 피해량에 적용하는 관통 감쇠율.
     * 예: 몸통 기본 피해 25 -> 첫 대상 25, 두 번째 대상 20 (25 × 0.8).
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Damage", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PenetrationFalloff = 0.8f;

    /** 소음기 없이 발사했을 때 한 발당 발생하는 소음 수치. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Noise", meta = (ClampMin = "0.0"))
    float NoiseEmittedPerShot = 8.0f;
};
