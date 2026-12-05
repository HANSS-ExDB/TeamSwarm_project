// CombatDamageComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Types/HordeTypes.h"
#include "CombatDamageComponent.generated.h"

class AActor;
/**
 * 발사 소음 이벤트.
 * InShooter : 사격한 Owner 액터
 * InNoiseLocation : 소음이 발생한 위치
 * InNoiseLoudness : 소음 크기 (UWeaponDataAsset::NoiseEmittedPerShot)
 * Horde/AI 파트가 구독해 소음 누적이나 AI 반응에 연결한다.
 * 소음 크기가 0보다 클 때 발생한다
 */
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnWeaponNoiseEmitted, AActor* /*InShooter*/, const FVector& /*InNoiseLocation*/, float /*InNoiseLoudness*/);

class AController;
class UDataTable;
class UWeaponDataAsset;
struct FHitResult;

/**
 * 무기 데이터와 피격 부위 배율 테이블을 이용해 데미지를 계산하고,
 * 서버 권한에서 IDamageable 대상에게 적용하는 컴포넌트.
 * 밸런스 데이터만 에디터/블루프린트에서 설정하고, 로직은 C++에서만 호출한다.
 */
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class TEAMSWARM_PROJECT_API UCombatDamageComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCombatDamageComponent();

    /**
     * 최종 데미지 = BaseDamage × 부위 배율 × PenetrationFalloff ^ PenetrationIndex
     * 데이터가 잘못되었거나 PenetrationIndex가 유효 범위를 벗어나면 false를 반환한다.
     */
    bool bCalculateWeaponDamage(const UWeaponDataAsset* InWeaponData, EHitZone InHitZone, int32 InPenetrationIndex, float& OutDamage) const;

    /**
     * 데미지를 계산해 대상에게 적용한다. 서버 권한에서만 동작한다.
     * 적용에 성공하면 true를 반환한다.
     */
    bool bApplyWeaponDamage(AActor* InTarget, const UWeaponDataAsset* InWeaponData, EHitZone InHitZone, int32 InPenetrationIndex, EStatusEffectType InStatusEffect);

    /**
     * 피격 결과에서 대상 액터와 피격 부위를 얻어 bApplyWeaponDamage로 데미지를 적용한다.
     * 유효한 대상 액터가 없으면 false를 반환한다.
     * 서버 권한 검사와 실제 적용은 bApplyWeaponDamage가 담당한다.
     */
    bool bApplyHitResultDamage(const FHitResult& InHitResult, const UWeaponDataAsset* InWeaponData, int32 InPenetrationIndex, EStatusEffectType InStatusEffect);

    /**
    * 한 번의 사격에서 얻은 피격 결과 배열로 관통 데미지를 적용한다.
    * - 가까운 결과부터 처리하고, 같은 액터는 한 번만 처리한다.
    * - IDamageable을 구현한 액터에만 bApplyHitResultDamage로 데미지를 적용한다.
    * - 실제 적용된 대상마다 관통 인덱스를 0부터 1씩 증가시키고, WeaponPenetration 수만큼 적용하면 종료한다.
    * - IDamageable인 Overlap 결과는 처리하고, IDamageable이 아닌 Overlap 결과는 건너뛴다.
    * - IDamageable이 아닌 Blocking Hit를 만나면 종료한다.
    */
    int32 ApplyPenetratingHitResults(const TArray<FHitResult>& InHitResults, const UWeaponDataAsset* InWeaponData, EStatusEffectType InStatusEffect);

    /**
     * 서버에서 히트스캔 사격 한 발을 처리한다.
     * InTraceStart에서 InShotDirection 방향으로 InRange만큼 ECC_Visibility 멀티 라인 트레이스를 실행하고,
     * 결과를 ApplyPenetratingHitResults()에 넘겨 부위별 데미지와 관통을 적용한다.
     * 서버 권한, Owner, 무기 데이터, 사거리, 방향이 유효하지 않으면 0을 반환한다.
     * 데미지를 적용한 대상 수를 반환한다.
     */
    int32 FireHitscanShot(const FVector& InTraceStart, const FVector& InShotDirection, float InRange, const UWeaponDataAsset* InWeaponData, EStatusEffectType InStatusEffect);

    /**
     * 서버에서 사격이 실행될 때 Broadcast되는 발사 소음 이벤트.
     * 명중 여부와 관계없이 발사할 때마다 발생한다.
     * 네이티브 델리게이트이므로 C++에서만 구독할 수 있다. 예: OnWeaponNoiseEmitted.AddUObject(this, &UMyClass::HandleNoise);
     */
    FOnWeaponNoiseEmitted OnWeaponNoiseEmitted;

    /**
     * 피격 결과의 BoneName으로 피격 부위를 판정한다. 대소문자를 구분하지 않는다.
     * - "head" 포함: Head
     * - "arm", "hand", "leg", "thigh", "calf", "foot" 중 하나 포함: Limb
     * - BoneName이 없거나 그 외: Body
     */
    static EHitZone ResolveHitZoneFromHitResult(const FHitResult& InHitResult);

protected:
    /** 피격 부위별 배율 테이블. 행 구조체는 FHitZoneMultiplierRow, 행 이름은 Body, Head, Limb를 사용한다. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Damage", meta = (RequiredAssetDataTags = "RowStructure=/Script/TeamSwarm_project.HitZoneMultiplierRow"))
    TObjectPtr<UDataTable> HitZoneMultiplierTable;

private:
    bool bGetHitZoneMultiplier(EHitZone InHitZone, float& OutMultiplier) const;

    static FName GetHitZoneRowName(EHitZone InHitZone);

    AController* GetOwnerInstigatorController() const;
};