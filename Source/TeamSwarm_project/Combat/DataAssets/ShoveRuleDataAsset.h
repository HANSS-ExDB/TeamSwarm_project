// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ShoveRuleDataAsset.generated.h"

/**
 *
 */
UCLASS(BlueprintType)
class TEAMSWARM_PROJECT_API UShoveRuleDataAsset : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    /** 밀치기 반경(cm). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Shove", meta = (ClampMin = "0.0"))
    float ShoveRange = 150.0f;

    /** 전방 부채꼴 전체 각도(degree). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Shove", meta = (ClampMin = "0.0", ClampMax = "180.0"))
    float ShoveAngle = 90.0f;

    /** 임시 밀치기 피해량. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Shove", meta = (ClampMin = "0.0"))
    float ShoveDamage = 5.0f;

    /** 밀치기에 필요한 스태미나. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Shove", meta = (ClampMin = "0.0"))
    float ShoveStaminaCost = 20.0f;

    /** 임시 밀치기 재사용 대기시간(초). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Shove", meta = (ClampMin = "0.0"))
    float ShoveCooldown = 1.0f;

    /** 스태미나가 0일 때 적용할 넉백 거리 배율. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Shove", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float LowStaminaKnockbackRatio = 0.5f;
};