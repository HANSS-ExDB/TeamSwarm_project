// Fill out your copyright notice in the Description page of Project Settings.


#include "Combat/DataAssets/ElementalRuleDataAsset.h"


DEFINE_LOG_CATEGORY_STATIC(LogElementalRule, Log, All);

bool UElementalRuleDataAsset::IsConfigurationValid() const
{
	auto CheckFiniteNonNegative = [this](float InValue, const TCHAR* InPropertyName) -> bool // 람다 캡처에 this를 사용하여 멤버 변수에 접근
        {
            if (!FMath::IsFinite(InValue) || InValue < 0.0f)
            {
                UE_LOG(LogElementalRule, Warning, TEXT("IsConfigurationValid: %s must be a finite value of 0 or greater in %s."), InPropertyName, *GetName());
                return false;
            }

            return true;
        };

    
	if (!CheckFiniteNonNegative(FireZoneDuration, TEXT("FireZoneDuration"))) // 화염 지대 지속시간이 유효한지 확인합니다.
    {
        return false;
    }

	if (!CheckFiniteNonNegative(BurnDuration, TEXT("BurnDuration")))        // 화상 지속시간이 유효한지 확인합니다.
    {
        return false;
    }

 
	if (!FMath::IsFinite(BurnTickInterval) || BurnTickInterval <= 0.0f)    // 화상 틱 간격이 유한한지 또는 0보다 작거나같은지 확인합니다. 
    {
        UE_LOG(LogElementalRule, Warning, TEXT("IsConfigurationValid: BurnTickInterval must be a finite value greater than 0 in %s."), *GetName());
        return false;
    }

	if (!CheckFiniteNonNegative(BurnTickDamage, TEXT("BurnTickDamage")))   // 화상 틱 피해량이 유효한지 확인합니다.
    {
        return false;
    }

	if (!FMath::IsFinite(FireFriendlyFireRatio) || FireFriendlyFireRatio < 0.0f || FireFriendlyFireRatio > 1.0f) // 화염 아군 피해 비율이 유한한지 또는 0보다 작거나 1보다 큰지 확인합니다.
    {
        UE_LOG(LogElementalRule, Warning, TEXT("IsConfigurationValid: FireFriendlyFireRatio must be a finite value within [0, 1] in %s."), *GetName());
        return false;
    }

	if (!CheckFiniteNonNegative(ElectricShockDamage, TEXT("ElectricShockDamage"))) // 감전 피해량이 유효한지 확인합니다.
    {
        return false;
    }

	if (!CheckFiniteNonNegative(ElectrifiedDuration, TEXT("ElectrifiedDuration"))) // 감전 지속시간이 유효한지 확인합니다.
    {
        return false;
    }

	if (ElectricMaxTargets < 1)                                                    // 감전 최대 대상 수가 1보다 작은지 확인합니다.
    {
        UE_LOG(LogElementalRule, Warning, TEXT("IsConfigurationValid: ElectricMaxTargets must be at least 1 in %s."), *GetName());
        return false;
    }

	if (!CheckFiniteNonNegative(ShockImmunityWindow, TEXT("ShockImmunityWindow"))) // 감전 면역 시간 창이 유효한지 확인합니다.
    {
        return false;
    }

    return true;
}