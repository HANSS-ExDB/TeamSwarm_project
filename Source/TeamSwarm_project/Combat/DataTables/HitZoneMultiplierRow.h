// HitZoneMultiplierRow.h

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HitZoneMultiplierRow.generated.h"

/**
 * 피격 부위별 피해 배율을 정의하는 데이터 테이블 행.
 */
USTRUCT(BlueprintType)
struct TEAMSWARM_PROJECT_API FHitZoneMultiplierRow : public FTableRowBase
{
    GENERATED_BODY()

public:
    /** 몸통 기준 기본 피해에 곱하는 부위별 피해 배율. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitZone", meta = (ClampMin = "0.0"))
    float DamageMultiplier = 1.0f;
};