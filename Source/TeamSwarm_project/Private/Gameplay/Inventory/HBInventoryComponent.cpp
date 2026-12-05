#include "Gameplay/Inventory/HBInventoryComponent.h"

// 생성자
UHBInventoryComponent::UHBInventoryComponent()
{
    // 매 프레임 갱신할 필요가 없으므로 Tick 비활성화
    PrimaryComponentTick.bCanEverTick = false;
}

// 인벤토리에 아이템을 추가하는 함수
bool UHBInventoryComponent::AddItem(
    FName ItemID, FText ItemName, int32 Amount)
{
    // 아이템 ID가 없거나 수량이 0 이하라면 추가 실패
    if (ItemID.IsNone() || Amount <= 0)
    {
        return false;
    }

    // 인벤토리 배열을 순회하며 동일한 아이템 검색
    for (FHBInventorySlot& Slot : InventorySlots)
    {
        // 기존 아이템과 추가할 아이템의 ID가 동일한 경우
        if (Slot.ItemID == ItemID)
        {
            // 참조를 통해 기존 아이템의 실제 수량 증가
            Slot.ItemAmount += Amount;

            // 추가에 성공했으므로 함수 전체 종료
            return true;
        }
    }

    // 동일한 아이템이 없다면 새로운 슬롯 생성
    FHBInventorySlot NewSlot;

    // 새로운 슬롯에 아이템 정보 저장
    NewSlot.ItemID = ItemID;
    NewSlot.ItemName = ItemName;
    NewSlot.ItemAmount = Amount;

    // 인벤토리 배열에 새로운 슬롯 추가
    InventorySlots.Add(NewSlot);

    // 아이템 추가 성공
    return true;
}