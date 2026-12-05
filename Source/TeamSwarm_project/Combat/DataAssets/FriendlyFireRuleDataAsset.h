#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "FriendlyFireRuleDataAsset.generated.h"

/**
 * 한 난이도의 아군 오사 규칙을 정의하는 데이터 에셋.
 * 난이도마다 에셋을 하나씩 만든다. (예: DA_FriendlyFire_Normal, DA_FriendlyFire_Hard)
 * 폭발물과 중화기도 별도 예외 없이 이 난이도 규칙을 따른다.
 *
 * TODO: ElementalRuleDataAsset::FireFriendlyFireRatio와의 적용 우선순위는 팀 결정 후 명시한다.
 */
UCLASS(BlueprintType)
class TEAMSWARM_PROJECT_API UFriendlyFireRuleDataAsset : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    /**
     * 아군에게 실제 적용할 피해 비율. 0이면 피해 없음, 1이면 피해 전부 적용.
     * 감소율이 아니라 적용 비율이다. 예: 피해 20~30% 감소 → 0.8~0.7.
     * 일반 난이도는 0.0이다.
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|FriendlyFire", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float FriendlyFireDamageMultiplier = 0.0f;

    /** 아군 피해가 무효여도 피격 경고를 표시할지 여부. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|FriendlyFire")
    bool bShowFriendlyFireHitWarning = true;

    /**
     * 플레이어가 설치한 자동 포탑이 아군 플레이어에게 주는 피해를 무효로 한다.
     * 모든 난이도에 공통인 고정 규칙이므로 에디터에서 표시만 하고 수정할 수 없다.
     */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|FriendlyFire|Fixed Rules")
    bool bIgnorePlayerTurretFriendlyFire = true;

    /**
     * 전기 철조망이 아군 플레이어에게 주는 피해를 무효로 한다.
     * 모든 난이도에 공통인 고정 규칙이므로 에디터에서 표시만 하고 수정할 수 없다.
     */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|FriendlyFire|Fixed Rules")
    bool bIgnoreElectricFenceFriendlyFire = true;

    /**
     * 설정값이 규칙에 맞는지 확인한다.
     * - FriendlyFireDamageMultiplier: 유한한 [0, 1] 범위
     * - 포탑/철조망 고정 규칙: 반드시 true
     * 잘못된 값이 있으면 경고 로그를 남기고 false를 반환한다.
     */
    bool IsConfigurationValid() const;
};