#include "Gameplay/Items/HBAmmoItem.h"
#include "Gameplay/Items/HBItemComponent.h"
#include "GameFramework/Pawn.h"

// 생성자
AHBAmmoItem::AHBAmmoItem()
{
    // 아이템의 기본 이름 설정
    // 상호작용 UI에 표시되는 아이템 이름에 사용
    ItemName = FText::FromString(TEXT("탄약"));

    // 아이템 획득 시 지급할 기본 탄약 수량
    ItemAmount = 30;

    // 기본 탄약 종류를 5.56mm로 설정
    // 블루프린트에서 다른 탄약 종류로 변경 가능
    AmmoType = EHBAmmoType::Ammo_556;
}

// 부모 클래스인 HBItemBase의 아이템 효과 적용 함수를 재정의
// Interactor : 해당 아이템과 상호작용한 플레이어
bool AHBAmmoItem::ApplyItemEffect(APawn* Interactor)
{
    // 상호작용을 시도한 플레이어가 유효한지 검사
    // 유효하지 않으면 아이템 획득 실패 처리
    if (!IsValid(Interactor))
    {
        return false;
    }

    // 상호작용한 플레이어에게 부착되어 있는
    // HBItemComponent를 검색하여 가져옴
    //
    // 특정 캐릭터 클래스로 Cast하지 않고
    // 컴포넌트를 직접 검색하여 클래스 간 의존성을 줄임
    UHBItemComponent* ItemComponent =
        Interactor->FindComponentByClass<UHBItemComponent>();

    // 아이템 관리 컴포넌트가 존재하지 않거나
    // 획득할 탄약 수량이 0 이하라면 획득 실패 처리
    if (!IsValid(ItemComponent) || ItemAmount <= 0)
    {
        return false;
    }

    // 플레이어의 아이템 관리 컴포넌트에
    // 현재 아이템의 탄약 종류와 획득 수량을 전달
    // AddAmmo 함수를 호출하여 실제 탄약 보유량 증가
    ItemComponent->AddAmmo(AmmoType, ItemAmount);

    // 아이템 효과 적용 성공
    // 부모 클래스에서 반환값을 확인한 후 아이템 제거
    return true;
}