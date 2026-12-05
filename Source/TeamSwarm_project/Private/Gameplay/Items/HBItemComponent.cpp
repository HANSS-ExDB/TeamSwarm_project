#include "Gameplay/Items/HBItemComponent.h"

// 생성자
UHBItemComponent::UHBItemComponent()
{
    // 탄약 보유량은 아이템 획득 시에만 변경되므로
    // 매 프레임 실행되는 Tick 기능을 비활성화
    PrimaryComponentTick.bCanEverTick = false;
}

// 특정 종류의 탄약을 획득하고 보유량을 증가시키는 함수
void UHBItemComponent::AddAmmo(EHBAmmoType AmmoType, int32 Amount)
{
    // 획득하려는 탄약 수량이 0 이하라면
    // 잘못된 수량이므로 함수 종료
    if (Amount <= 0)
    {
        return;
    }

    // TMap에서 전달받은 탄약 종류(Key)를 검색
    // 이미 존재하면 기존 보유량(Value)을 가져오고
    // 존재하지 않으면 보유량이 0인 새로운 항목을 생성
    //
    // 참조(&)를 사용하여 TMap 내부의 실제 값에 접근
    int32& CurrentAmmo = AmmoInventory.FindOrAdd(AmmoType);

    // 기존 탄약 보유량에 획득한 탄약 수량을 추가
    CurrentAmmo += Amount;

    // 디버깅을 위해 탄약 종류, 획득량, 현재 보유량 출력
    // GetValueAsString : 열거형 값을 문자열로 변환
    UE_LOG(LogTemp, Warning,
        TEXT("Ammo : %s / Added : %d / Total : %d"),
        *UEnum::GetValueAsString(AmmoType),
        Amount,
        CurrentAmmo);
}

// 특정 종류의 탄약 보유량을 반환하는 함수
int32 UHBItemComponent::GetAmmo(EHBAmmoType AmmoType) const
{
    // TMap에서 해당 탄약 종류의 보유량을 검색하여 반환
    // 해당 탄약이 존재하지 않으면 기본값인 0을 반환
    // const : 함수 내부에서 객체의 멤버 변수를 변경하지 않음
    return AmmoInventory.FindRef(AmmoType);
}

// =========================
// 체력 관리 기능 (테스트용)
// =========================

// 플레이어의 체력을 회복하는 함수
bool UHBItemComponent::Heal(float Amount)
{
    // 회복량이 0 이하이거나
    // 현재 체력이 최대 체력이라면 회복 실패
    if (Amount <= 0.0f || CurrentHealth >= MaxHealth)
    {
        return false;
    }

    // 회복하기 전 체력 저장
    float PreviousHealth = CurrentHealth;

    // 최대 체력을 초과하지 않도록 제한하면서 회복
    CurrentHealth = FMath::Clamp(
        CurrentHealth + Amount,
        0.0f,
        MaxHealth
    );

    // 실제로 회복된 체력 계산
    float ActualHeal = CurrentHealth - PreviousHealth;

    // 회복량 및 현재 체력 디버깅 로그 출력
    UE_LOG(LogTemp, Warning,
        TEXT("Heal : +%.1f / Health : %.1f / %.1f"),
        ActualHeal,
        CurrentHealth,
        MaxHealth);

    // 체력 회복 성공
    return true;
}

// 현재 체력을 반환하는 함수
float UHBItemComponent::GetCurrentHealth() const
{
    return CurrentHealth;
}

// 최대 체력을 반환하는 함수
float UHBItemComponent::GetMaxHealth() const
{
    return MaxHealth;
}