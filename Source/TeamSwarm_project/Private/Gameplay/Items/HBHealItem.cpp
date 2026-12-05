#include "Gameplay/Items/HBHealItem.h"
#include "Gameplay/Items/HBItemComponent.h"
#include "GameFramework/Pawn.h"

// 생성자
AHBHealItem::AHBHealItem()
{
    // 회복 아이템의 기본 이름 설정
    ItemName = FText::FromString(TEXT("회복 아이템"));

    // 아이템 획득 시 회복할 기본 체력 수치
    ItemAmount = 30;
}

// 회복 아이템의 효과를 적용하는 함수
bool AHBHealItem::ApplyItemEffect(APawn* Interactor)
{
    // 상호작용을 시도한 플레이어의 유효성 검사
    if (!IsValid(Interactor))
    {
        return false;
    }

    // 플레이어에게 부착된 아이템 관리 컴포넌트 검색
    UHBItemComponent* ItemComponent =
        Interactor->FindComponentByClass<UHBItemComponent>();

    // 컴포넌트가 없거나 회복량이 0 이하라면
    // 아이템 효과 적용 실패
    if (!IsValid(ItemComponent) || ItemAmount <= 0)
    {
        return false;
    }

    // Heal 함수를 호출하여 플레이어의 체력 회복
    // int32 타입의 ItemAmount를 float 타입으로 변환
    //
    // 회복 성공 시 true 반환 → 아이템 제거
    // 회복 실패 시 false 반환 → 아이템 유지
    return ItemComponent->Heal(static_cast<float>(ItemAmount));
}