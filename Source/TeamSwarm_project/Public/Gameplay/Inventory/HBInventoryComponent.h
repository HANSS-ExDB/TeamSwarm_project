#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Gameplay/Inventory/HBInventoryTypes.h"
#include "HBInventoryComponent.generated.h"

// 플레이어의 인벤토리 데이터를 관리하는 컴포넌트
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TEAMSWARM_PROJECT_API UHBInventoryComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    // 생성자
    UHBInventoryComponent();

    // 인벤토리에 아이템을 추가하는 함수
    UFUNCTION(BlueprintCallable, Category = "Inventory")
    bool AddItem(FName ItemID, FText ItemName, int32 Amount);

protected:
    // 인벤토리에 보관된 아이템 슬롯 배열
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
    TArray<FHBInventorySlot> InventorySlots;
};