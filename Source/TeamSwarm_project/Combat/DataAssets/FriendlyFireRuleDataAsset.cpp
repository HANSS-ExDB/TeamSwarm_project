#include "Combat/DataAssets/FriendlyFireRuleDataAsset.h"

DEFINE_LOG_CATEGORY_STATIC(LogFriendlyFireRule, Log, All);

bool UFriendlyFireRuleDataAsset::IsConfigurationValid() const
{
	if (!FMath::IsFinite(FriendlyFireDamageMultiplier) // 아군에 실제 적용할 피해 비율이 유한한 값인지 0보다 작은지 1보다 큰지 확인합니다
        || FriendlyFireDamageMultiplier < 0.0f
        || FriendlyFireDamageMultiplier > 1.0f)
    {
        UE_LOG(
            LogFriendlyFireRule,
            Warning,
            TEXT("IsConfigurationValid: FriendlyFireDamageMultiplier must be within [0, 1] in %s."),
            *GetName());

        return false;
    }


	if (!bIgnorePlayerTurretFriendlyFire) // 아군 플레이어가 설치한 자동 포탑이 아군 플레이어에게 주는 피해를 무효로 하는 고정 규칙을 확인합니다
    {
        UE_LOG(
            LogFriendlyFireRule,
            Warning,
            TEXT("IsConfigurationValid: bIgnorePlayerTurretFriendlyFire must be true in %s. Player turrets must never damage allies."),
            *GetName());

        return false;
    }

	if (!bIgnoreElectricFenceFriendlyFire) // 아군 플레이어가 설치한 전기 철조망이 아군 플레이어에게 주는 피해를 무효로 하는 고정 규칙을 확인합니다
    {
        UE_LOG(
            LogFriendlyFireRule,
            Warning,
            TEXT("IsConfigurationValid: bIgnoreElectricFenceFriendlyFire must be true in %s. Electric fences must never damage allies."),
            *GetName());

        return false;
    }

    return true;
}