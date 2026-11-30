// CombatDamageComponent.cpp

#include "Combat/Components/CombatDamageComponent.h"

#include "Combat/DataAssets/WeaponDataAsset.h"
#include "Combat/DataTables/HitZoneMultiplierRow.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/Damageable.h"

DEFINE_LOG_CATEGORY_STATIC(LogCombatDamage, Log, All);

UCombatDamageComponent::UCombatDamageComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

bool UCombatDamageComponent::bCalculateWeaponDamage(const UWeaponDataAsset* InWeaponData, EHitZone InHitZone, int32 InPenetrationIndex, float& OutDamage) const
{
    OutDamage = 0.0f;

    if (!IsValid(InWeaponData))
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bCalculateWeaponDamage: WeaponData is invalid."));
        return false;
    }

    const float BaseDamage = InWeaponData->BaseDamage;
    const float PenetrationFalloff = InWeaponData->PenetrationFalloff;
    const int32 WeaponPenetration = InWeaponData->WeaponPenetration;

    if (!FMath::IsFinite(BaseDamage) || BaseDamage < 0.0f)
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bCalculateWeaponDamage: Invalid BaseDamage in %s."), *InWeaponData->GetName());
        return false;
    }

    if (!FMath::IsFinite(PenetrationFalloff) || PenetrationFalloff < 0.0f || PenetrationFalloff > 1.0f)
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bCalculateWeaponDamage: PenetrationFalloff must be within [0, 1] in %s."), *InWeaponData->GetName());
        return false;
    }

    if (WeaponPenetration < 1)
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bCalculateWeaponDamage: WeaponPenetration must be at least 1 in %s."), *InWeaponData->GetName());
        return false;
    }

    if (InPenetrationIndex < 0 || InPenetrationIndex >= WeaponPenetration)
    {
        UE_LOG(LogCombatDamage, Verbose, TEXT("bCalculateWeaponDamage: PenetrationIndex %d out of range (WeaponPenetration %d)."),
            InPenetrationIndex, WeaponPenetration);
        return false;
    }

    float HitZoneMultiplier = 0.0f;
    if (!bGetHitZoneMultiplier(InHitZone, HitZoneMultiplier))
    {
        return false;
    }

    const float FalloffScale = FMath::Pow(PenetrationFalloff, static_cast<float>(InPenetrationIndex));
    const float FinalDamage = BaseDamage * HitZoneMultiplier * FalloffScale;

    if (!FMath::IsFinite(FinalDamage) || FinalDamage < 0.0f)
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bCalculateWeaponDamage: Calculated damage is not a valid number."));
        return false;
    }

    OutDamage = FinalDamage;
    return true;
}

bool UCombatDamageComponent::bApplyWeaponDamage(AActor* InTarget, const UWeaponDataAsset* InWeaponData, EHitZone InHitZone, int32 InPenetrationIndex, EStatusEffectType InStatusEffect)
{
    AActor* Owner = GetOwner();
    if (!IsValid(Owner) || !Owner->HasAuthority())
    {
        return false;
    }

    if (!IsValid(InTarget) || !InTarget->GetClass()->ImplementsInterface(UDamageable::StaticClass()))
    {
        return false;
    }

    float FinalDamage = 0.0f;
    if (!bCalculateWeaponDamage(InWeaponData, InHitZone, InPenetrationIndex, FinalDamage))
    {
        return false;
    }

    FHordeDamageInfo DamageInfo;
    DamageInfo.BaseDamage = FinalDamage;
    DamageInfo.HitZone = InHitZone;
    DamageInfo.StatusEffect = InStatusEffect;
    DamageInfo.DamageCauser = Owner;
    DamageInfo.InstigatorController = GetOwnerInstigatorController();
    DamageInfo.bIsFriendlyFire = false;

    IDamageable::Execute_ApplyHordeDamage(InTarget, DamageInfo);

    return true;
}

bool UCombatDamageComponent::bGetHitZoneMultiplier(EHitZone InHitZone, float& OutMultiplier) const
{
    OutMultiplier = 0.0f;

    if (!IsValid(HitZoneMultiplierTable))
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bGetHitZoneMultiplier: HitZoneMultiplierTable is not set on %s."), *GetName());
        return false;
    }

    if (HitZoneMultiplierTable->GetRowStruct() != FHitZoneMultiplierRow::StaticStruct())
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bGetHitZoneMultiplier: %s does not use FHitZoneMultiplierRow."), *HitZoneMultiplierTable->GetName());
        return false;
    }

    const FName RowName = GetHitZoneRowName(InHitZone);
    if (RowName.IsNone())
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bGetHitZoneMultiplier: Unsupported HitZone value %d."), static_cast<int32>(InHitZone));
        return false;
    }

    static const FString ContextString(TEXT("UCombatDamageComponent::bGetHitZoneMultiplier"));
    const FHitZoneMultiplierRow* Row = HitZoneMultiplierTable->FindRow<FHitZoneMultiplierRow>(RowName, ContextString, true);
    if (Row == nullptr)
    {
        return false;
    }

    if (!FMath::IsFinite(Row->DamageMultiplier) || Row->DamageMultiplier < 0.0f)
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bGetHitZoneMultiplier: Invalid DamageMultiplier in row %s."), *RowName.ToString());
        return false;
    }

    OutMultiplier = Row->DamageMultiplier;
    return true;
}

FName UCombatDamageComponent::GetHitZoneRowName(EHitZone InHitZone)
{
    switch (InHitZone)
    {
    case EHitZone::Body:
        return FName(TEXT("Body"));
    case EHitZone::Head:
        return FName(TEXT("Head"));
    case EHitZone::Limb:
        return FName(TEXT("Limb"));
    default:
        return NAME_None;
    }
}

AController* UCombatDamageComponent::GetOwnerInstigatorController() const
{
    AActor* Owner = GetOwner();
    if (!IsValid(Owner))
    {
        return nullptr;
    }

    if (AController* InstigatorController = Owner->GetInstigatorController())
    {
        return InstigatorController;
    }

    if (const APawn* OwnerPawn = Cast<APawn>(Owner))
    {
        return OwnerPawn->GetController();
    }

    return Cast<AController>(Owner);
}