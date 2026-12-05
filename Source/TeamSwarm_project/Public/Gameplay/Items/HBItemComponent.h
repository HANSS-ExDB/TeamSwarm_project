#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Gameplay/Items/HBAmmoItem.h"
#include "HBItemComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TEAMSWARM_PROJECT_API UHBItemComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UHBItemComponent();

    // =========================
    // 탄약 관리 기능
    // =========================

    // 탄약 획득 및 보유량 증가
    UFUNCTION(BlueprintCallable, Category = "Ammo")
    void AddAmmo(EHBAmmoType AmmoType, int32 Amount);

    // 특정 탄약의 현재 보유량 반환
    UFUNCTION(BlueprintPure, Category = "Ammo")
    int32 GetAmmo(EHBAmmoType AmmoType) const;

    // =========================
    // 체력 관리 기능 (테스트용)
    // =========================

    // 체력을 회복하고 성공 여부를 반환
    UFUNCTION(BlueprintCallable, Category = "Health")
    bool Heal(float Amount);

    // 현재 체력 반환
    UFUNCTION(BlueprintPure, Category = "Health")
    float GetCurrentHealth() const;

    // 최대 체력 반환
    UFUNCTION(BlueprintPure, Category = "Health")
    float GetMaxHealth() const;

protected:

    // 탄약 종류별 보유량 저장
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ammo")
    TMap<EHBAmmoType, int32> AmmoInventory;

    // 플레이어의 최대 체력
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
    float MaxHealth = 100.0f;

    // 플레이어의 현재 체력
    // 회복 아이템 테스트를 위해 50으로 시작
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
    float CurrentHealth = 50.0f;
};