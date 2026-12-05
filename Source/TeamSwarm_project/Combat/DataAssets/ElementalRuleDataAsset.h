// ElementalRuleDataAsset.h

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ElementalRuleDataAsset.generated.h"

/**
 * 화상/감전 상태이상의 밸런스 수치를 정의하는 데이터 전용 에셋.
 */
UCLASS(BlueprintType)
class TEAMSWARM_PROJECT_API UElementalRuleDataAsset : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:

    /**
     * 화상/감전 설정값이 유효한 범위인지 확인한다.
     * 잘못된 값이 있으면 경고 로그를 남기고 false를 반환한다.
     */
    bool IsConfigurationValid() const;

    /** 화염 지대가 유지되는 시간(초). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Elemental|Burn", meta = (ClampMin = "0.0", UIMin = "0.0"))
    float FireZoneDuration = 8.0f;

    /** 화상 상태가 유지되는 시간(초). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Elemental|Burn", meta = (ClampMin = "0.0", UIMin = "0.0"))
    float BurnDuration = 4.0f;

    /** 화상 피해가 적용되는 간격(초). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Elemental|Burn", meta = (ClampMin = "0.001", UIMin = "0.001"))
    float BurnTickInterval = 0.5f;

    /** 화상 틱마다 적용되는 피해량. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Elemental|Burn", meta = (ClampMin = "0.0", UIMin = "0.0"))
    float BurnTickDamage = 15.0f;

    /** 화염 피해가 아군에게 적용되는 비율. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Elemental|Burn", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
    float FireFriendlyFireRatio = 0.2f;

    /** 감전 시 적용되는 피해량. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Elemental|Electric", meta = (ClampMin = "0.0", UIMin = "0.0"))
    float ElectricShockDamage = 15.0f;

    /** 감전 상태가 유지되는 시간(초). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Elemental|Electric", meta = (ClampMin = "0.0", UIMin = "0.0"))
    float ElectrifiedDuration = 2.0f;

    /** 감전이 동시에 전달되는 최대 대상 수. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Elemental|Electric", meta = (ClampMin = "1", UIMin = "1"))
    int32 ElectricMaxTargets = 5;

    /** 감전 후 같은 대상이 다시 감전되지 않는 면역 시간(초). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Elemental|Electric", meta = (ClampMin = "0.0", UIMin = "0.0"))
    float ShockImmunityWindow = 1.5f;
};