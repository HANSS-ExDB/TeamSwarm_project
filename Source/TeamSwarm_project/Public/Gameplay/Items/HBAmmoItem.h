#pragma once

#include "CoreMinimal.h"
#include "Gameplay/Items/HBItemBase.h"
#include "HBAmmoItem.generated.h"

// 탄약 종류를 구분하는 열거형
UENUM(BlueprintType)
enum class EHBAmmoType : uint8
{
    Ammo_556     UMETA(DisplayName = "5.56mm"),
    Ammo_762     UMETA(DisplayName = "7.62mm"),
    Ammo_9mm     UMETA(DisplayName = "9mm"),
    Ammo_45ACP   UMETA(DisplayName = ".45 ACP"),
    Ammo_12Gauge UMETA(DisplayName = "12 Gauge")
};

UCLASS()
class TEAMSWARM_PROJECT_API AHBAmmoItem : public AHBItemBase
{
    GENERATED_BODY()

public:
    AHBAmmoItem();

protected:
    // 탄약 종류
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo")
    EHBAmmoType AmmoType = EHBAmmoType::Ammo_556;

    // 탄약 아이템 효과 재정의
    virtual bool ApplyItemEffect(APawn* Interactor) override;
};
