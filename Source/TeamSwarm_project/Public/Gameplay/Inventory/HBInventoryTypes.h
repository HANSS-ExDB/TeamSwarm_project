#pragma once

#include "CoreMinimal.h"
#include "HBInventoryTypes.generated.h"

// 인벤토리 슬롯 하나에 저장할 아이템 정보
USTRUCT(BlueprintType)
struct TEAMSWARM_PROJECT_API FHBInventorySlot
{
    GENERATED_BODY()

    // 아이템을 구분하기 위한 고유 ID
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
    FName ItemID = NAME_None;

    // 화면에 표시할 아이템 이름
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
    FText ItemName;

    // 해당 아이템의 보유 수량
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
    int32 ItemAmount = 0;
};