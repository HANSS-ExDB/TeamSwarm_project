// CombatDamageComponent.cpp

#include "Combat/Components/CombatDamageComponent.h"
#include "CollisionQueryParams.h"   // 라인 트레이스에서 Owner를 무시하도록 FCollisionQueryParams를 사용하기 위해 포함합니다.
#include "Engine/World.h"           // GetWorld()->LineTraceMultiByChannel을 호출하기 위해 포함합니다.
#include "Algo/StableSort.h"        // TArray를 정렬할 때 안정 정렬을 사용하기 위해 포함합니다.
#include "Combat/DataAssets/WeaponDataAsset.h"
#include "Combat/DataTables/HitZoneMultiplierRow.h"
#include "Engine/DataTable.h"
#include "Engine/HitResult.h"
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

//const UWeaponDataAsset* InWeaponData: 무기 데이터 에셋을 입력받습니다.const라서 함수 안에서 에셋 내용을 수정하지 않습니다.
//EHitZone InHitZone : 맞은 부위 정보입니다.예를 들어 머리, 몸통, 다리 등을 전달할 수 있어요.
//int32 InPenetrationIndex : 관통 순서나 인덱스를 나타내는 정수입니다.
//float& OutDamage : 계산된 데미지를 호출한 쪽에 돌려줄 출력 변수입니다.& 가 붙은 참조라 함수 안에서 값을 바꾸면 호출한 쪽 변수에도 반영됩니다.
bool UCombatDamageComponent::bCalculateWeaponDamage(const UWeaponDataAsset* InWeaponData, EHitZone InHitZone, int32 InPenetrationIndex, float& OutDamage) const
{
    OutDamage = 0.0f;

    if (!IsValid(InWeaponData))  // 무기 데이터 에셋이 유효한지 확인합니다.
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bCalculateWeaponDamage: WeaponData is invalid."));
        return false;
    }

    const float BaseDamage = InWeaponData->BaseDamage;                 // 기본 데미지
    const float PenetrationFalloff = InWeaponData->PenetrationFalloff; // 관통할 때마다 적용할 감소 비율
    const int32 WeaponPenetration = InWeaponData->WeaponPenetration;   // 관통 가능한 대상 수

    if (!FMath::IsFinite(BaseDamage) || BaseDamage < 0.0f)    // NaN, 무한대, 음수라면 계산을 중단합니다.
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bCalculateWeaponDamage: Invalid BaseDamage in %s."), *InWeaponData->GetName());
        return false;
    }

    if (!FMath::IsFinite(PenetrationFalloff) || PenetrationFalloff < 0.0f || PenetrationFalloff > 1.0f)    // 예: 0.7이면 관통할 때마다 이전 데미지의 70%가 적용됩니다.
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bCalculateWeaponDamage: PenetrationFalloff must be within [0, 1] in %s."), *InWeaponData->GetName());
        return false;
    }

    if (WeaponPenetration < 1)    // 관통 가능 수는 최소 1이어야 합니다.
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bCalculateWeaponDamage: WeaponPenetration must be at least 1 in %s."), *InWeaponData->GetName());
        return false;
    }

	if (InPenetrationIndex < 0 || InPenetrationIndex >= WeaponPenetration)    // 관통 인덱스가 유효한 범위인지 확인합니다, 예: 3이면 유효한 인덱스는 0, 1, 2입니다.
    {
        UE_LOG(LogCombatDamage, Verbose, TEXT("bCalculateWeaponDamage: PenetrationIndex %d out of range (WeaponPenetration %d)."),
            InPenetrationIndex, WeaponPenetration);
        return false;
    }

    float HitZoneMultiplier = 0.0f;
    if (!bGetHitZoneMultiplier(InHitZone, HitZoneMultiplier))    // 맞은 부위에 해당하는 데미지 배율을 구합니다, 예: 머리 2.0, 몸통 1.0, 팔·다리 0.5 등
    {
        return false;
    }

    // 관통 인덱스에 따른 데미지 감소량을 계산합니다.
    // 인덱스가 0이면 감소가 없고, 1이면 falloff를 한 번 적용합니다.
    // 예: PenetrationFalloff가 0.7이면 인덱스 2의 감소율은 0.7²입니다.
    const float FalloffScale = FMath::Pow(PenetrationFalloff, static_cast<float>(InPenetrationIndex));
    const float FinalDamage = BaseDamage * HitZoneMultiplier * FalloffScale;    // 최종 데미지 = 기본 데미지 × 부위별 배율 × 관통 감소율

    if (!FMath::IsFinite(FinalDamage) || FinalDamage < 0.0f)    // 계산 결과가 유한한 숫자이고 0 이상인지 확인합니다.
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bCalculateWeaponDamage: Calculated damage is not a valid number."));
        return false;
    }

    OutDamage = FinalDamage;    //계산 성공 출력값을 저장합니다
    return true;
}

// EStatusEffectType InStatusEffect : 공격에 적용할 상태 효과 종류입니다.
bool UCombatDamageComponent::bApplyWeaponDamage(AActor* InTarget, const UWeaponDataAsset* InWeaponData, EHitZone InHitZone, int32 InPenetrationIndex, EStatusEffectType InStatusEffect)
{
	AActor* Owner = GetOwner();                    // 이 컴포넌트를 가진 액터를 가져옵니다.
    if (!IsValid(Owner) || !Owner->HasAuthority()) // Owner가 유효하지 않거나 서버 권한이 없으면 함수를 중단합니다
    {
        return false;
    }

    if (!IsValid(InTarget) || !InTarget->GetClass()->ImplementsInterface(UDamageable::StaticClass())) // 데미지를 받을 InTarget이 유효한지, UDamageable 인터페이스를 구현했는지 확인합니다
    {
        return false;
    }

    float FinalDamage = 0.0f;
    if (!bCalculateWeaponDamage(InWeaponData, InHitZone, InPenetrationIndex, FinalDamage))
    {
        return false;
    }

	FHordeDamageInfo DamageInfo;    // 결과가 성공하면 FHordeDamageInfo 구조체를 만들어 데미지 정보를 채웁니다.
    DamageInfo.BaseDamage = FinalDamage;
    DamageInfo.HitZone = InHitZone;
    DamageInfo.StatusEffect = InStatusEffect;
    DamageInfo.DamageCauser = Owner;
    DamageInfo.InstigatorController = GetOwnerInstigatorController();
    DamageInfo.bIsFriendlyFire = false;

    // Combat 파트에서 계산한 데미지 정보를 Core/Network 파트의 IDamageable 인터페이스로 전달해,
    // 대상 액터의 데미지 처리를 연동하기 위해 호출한다.
    IDamageable::Execute_ApplyHordeDamage(InTarget, DamageInfo);

    return true;
}

bool UCombatDamageComponent::bApplyHitResultDamage(const FHitResult& InHitResult, const UWeaponDataAsset* InWeaponData, int32 InPenetrationIndex, EStatusEffectType InStatusEffect)
{
	AActor* HitActor = InHitResult.GetActor(); // 피격 결과에서 맞은 액터를 가져옵니다.
    if (!IsValid(HitActor))
    {
        return false;
    }

	const EHitZone HitZone = ResolveHitZoneFromHitResult(InHitResult); // 피격 결과에서 맞은 부위를 판정합니다. BoneName을 기반으로 머리, 몸통, 팔·다리 등을 구분합니다.

	return bApplyWeaponDamage(HitActor, InWeaponData, HitZone, InPenetrationIndex, InStatusEffect); // 맞은 액터와 판정된 부위 정보를 이용해 데미지를 적용합니다.
}

int32 UCombatDamageComponent::ApplyPenetratingHitResults(const TArray<FHitResult>& InHitResults, const UWeaponDataAsset* InWeaponData, EStatusEffectType InStatusEffect)
{
	if (!IsValid(InWeaponData) || InWeaponData->WeaponPenetration < 1) // 무기 데이터가 유효하지 않거나 관통 가능 수가 1 미만이면 적용할 수 없습니다.
    {
        return 0;
    }

    const int32 MaxTargets = InWeaponData->WeaponPenetration;

    TArray<const FHitResult*> SortedHits;
	SortedHits.Reserve(InHitResults.Num()); // InHitResults 배열의 크기만큼 미리 메모리를 예약합니다.

    for (const FHitResult& HitResult : InHitResults)
    {
        SortedHits.Add(&HitResult);
    }

    Algo::StableSort(SortedHits, [](const FHitResult* InLeft, const FHitResult* InRight)
        {
			return InLeft->Distance < InRight->Distance; // 피격 결과를 거리 순으로 정렬합니다. 가까운 결과부터 처리하기 위해서입니다.
        });

	TSet<const AActor*> ProcessedActors; // 이미 데미지를 적용한 액터를 추적하기 위해 TSet을 사용합니다. 같은 액터는 한 번만 처리합니다.
	int32 AppliedCount = 0;              // 실제로 데미지가 적용된 대상 수를 카운트합니다.

    for (const FHitResult* HitResult : SortedHits)
    {
		const AActor* HitActor = HitResult->GetActor();                               // 피격 결과에서 맞은 액터를 가져옵니다.
        const bool bIsDamageable = IsValid(HitActor)
			&& HitActor->GetClass()->ImplementsInterface(UDamageable::StaticClass()); // 맞은 액터가 유효하고 UDamageable 인터페이스를 구현했는지 확인합니다.

        if (!bIsDamageable)
        {
            if (HitResult->bBlockingHit)
            {
				break;                   // Blocking Hit를 만나면 관통이 막히므로 루프를 종료합니다.
            }

            continue;
        }

        if (ProcessedActors.Contains(HitActor))
        {
			continue;                   // 이미 데미지를 적용한 액터는 건너뜁니다. 같은 액터는 한 번만 처리합니다.
        }

        ProcessedActors.Add(HitActor);

		if (bApplyHitResultDamage(*HitResult, InWeaponData, AppliedCount, InStatusEffect)) // 데미지 적용에 성공여부를 판단합니다.
        {
            ++AppliedCount;

            if (AppliedCount >= MaxTargets)
            {
				break;                 // 관통 가능 수를 초과하면 루프를 종료합니다.
            }
        }
    }

    return AppliedCount;
}

int32 UCombatDamageComponent::FireHitscanShot(const FVector& InTraceStart, const FVector& InShotDirection, float InRange, const UWeaponDataAsset* InWeaponData, EStatusEffectType InStatusEffect)
{
	AActor* Owner = GetOwner();                    // 이 컴포넌트를 가진 액터를 가져옵니다.
    if (!IsValid(Owner) || !Owner->HasAuthority()) // 사격 판정은 서버 권한에서만 진행합니다.
    {
        return 0;
    }

    if (!IsValid(InWeaponData))                    // 무기 데이터가 없으면 데미지를 계산할 수 없습니다.
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("FireHitscanShot: WeaponData is invalid."));
        return 0;
    }

    if (!FMath::IsFinite(InRange) || InRange <= 0.0f) // 사거리는 유한한 양수여야 합니다.
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("FireHitscanShot: Range must be a finite positive value."));
        return 0;
    }

    if (InTraceStart.ContainsNaN())                // 시작 위치에 NaN이 있으면 트레이스를 실행하지 않습니다.
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("FireHitscanShot: TraceStart contains NaN."));
        return 0;
    }

    const FVector ShotDirection = InShotDirection.GetSafeNormal(); // 방향을 길이 1로 정규화합니다. 0 벡터나 NaN이면 0 벡터가 됩니다. 원하는 사거리를 따로 곱해 거리를 정확히 제어하기 위함입니다
    if (ShotDirection.IsNearlyZero())
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("FireHitscanShot: ShotDirection is zero or invalid."));
        return 0;
    }

    UWorld* World = GetWorld();
    if (World == nullptr)
    {
        return 0;
    } 

    const FVector TraceEnd = InTraceStart + ShotDirection * InRange;  // 트레이스 끝 위치 = 트레이스 시작 위치 + 방향 예) (0.8, 0.6, 0)* 사거리(1000cm)
    if (TraceEnd.ContainsNaN())                                       // 끝점 계산 결과가 유효한 좌표인지 확인합니다.
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("FireHitscanShot: TraceEnd is invalid."));
        return 0;
    }

	const float NoiseLoudness = InWeaponData->NoiseEmittedPerShot; // 무기 데이터에서 발사 소음 크기를 가져옵니다.
	if (!FMath::IsFinite(NoiseLoudness) || NoiseLoudness < 0.0f)   // 소음 크기는 유한한 0 이상이어야 합니다.
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("FireHitscanShot: Invalid NoiseEmittedPerShot in %s. Noise event skipped."), *InWeaponData->GetName());
    }
    else if (NoiseLoudness > 0.0f)
    {
		OnWeaponNoiseEmitted.Broadcast(Owner, Owner->GetActorLocation(), NoiseLoudness); // 발사 소음 이벤트를 브로드캐스트합니다. 명중 여부와 관계없이 발사할 때마다 발생합니다.
    }
    
    // 사수 자신이 맞지 않도록 Owner를 트레이스에서 제외합니다.
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CombatHitscanTrace), false, Owner);

    // 멀티 트레이스는 첫 Blocking Hit까지의 Overlap 결과를 모두 반환합니다.
    // 좀비는 Overlap, 벽은 Block으로 응답해야 관통이 성립합니다.
    TArray<FHitResult> HitResults;
	World->LineTraceMultiByChannel(HitResults, InTraceStart, TraceEnd, ECC_Visibility, QueryParams); // ECC_Visibility 채널로 라인 트레이스를 실행합니다. 결과는 HitResults 배열에 저장됩니다.

    if (HitResults.Num() == 0)                     // 아무것도 맞지 않았으면 적용할 대상이 없습니다.
    {
        return 0;
    }

    return ApplyPenetratingHitResults(HitResults, InWeaponData, InStatusEffect); // 부위 판정, 중복 제거, 관통 감쇠, 실제 데미지 적용은 기존 함수에 맡깁니다.
}

EHitZone UCombatDamageComponent::ResolveHitZoneFromHitResult(const FHitResult& InHitResult)
{
    if (InHitResult.BoneName.IsNone())
    {
        return EHitZone::Body; // 맞은 본(Bone) 이름이 없으면 몸통으로 일단 처리
    }

    const FString BoneString = InHitResult.BoneName.ToString();

	if (BoneString.Contains(TEXT("head"), ESearchCase::IgnoreCase)) // 대소문자 구분 없이 "head"가 포함되어 있으면 머리로 판정합니다.
    {
        return EHitZone::Head;
    }

    static const TCHAR* const LimbKeywords[] = // 목록을 실제 본 이름에 맞춰야합니다.(팔다리 본 이름에서 찾을 단어들을 모아 둔 배열이에요)
    {
        TEXT("arm"),
        TEXT("hand"),
        TEXT("leg"),
        TEXT("thigh"),
        TEXT("calf"),
        TEXT("foot")
    };

    for (const TCHAR* LimbKeyword : LimbKeywords)
    {
        if (BoneString.Contains(LimbKeyword, ESearchCase::IgnoreCase))
        {
            return EHitZone::Limb;
        }
    }

    return EHitZone::Body;
}

bool UCombatDamageComponent::bGetHitZoneMultiplier(EHitZone InHitZone, float& OutMultiplier) const
{
    OutMultiplier = 0.0f;

    if (!IsValid(HitZoneMultiplierTable))
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bGetHitZoneMultiplier: HitZoneMultiplierTable is not set on %s."), *GetName());
        return false;
    }

    if (HitZoneMultiplierTable->GetRowStruct() != FHitZoneMultiplierRow::StaticStruct())    // 타입이 다를 때 오류 처리 코드를 실행하기 위해서예요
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
    const FHitZoneMultiplierRow* Row = HitZoneMultiplierTable->FindRow<FHitZoneMultiplierRow>(RowName, ContextString, true);    // ContextString을 로그용 설명으로 사용해, 데이터 테이블에서 RowName과 일치하는 FHitZoneMultiplierRow 행을 찾습니다.
    if (Row == nullptr)
    {
        return false;
    }

	if (!FMath::IsFinite(Row->DamageMultiplier) || Row->DamageMultiplier < 0.0f) // 배율이 유한한 숫자이고 0 이상인지 확인합니다.
    {
        UE_LOG(LogCombatDamage, Warning, TEXT("bGetHitZoneMultiplier: Invalid DamageMultiplier in row %s."), *RowName.ToString());
        return false;
    }

    OutMultiplier = Row->DamageMultiplier;
    return true;
}

//HitZone 값에 대응하는 DataTable 행 이름을 반환합니다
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

// 컴포넌트의 소유자(Owner)와 연결된 컨트롤러를 찾아 반환합니다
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

    if (const APawn* OwnerPawn = Cast<APawn>(Owner)) // Owner가 캐릭터 같은 Pawn인지 확인하고, 맞으면 그 Pawn을 조종하는 컨트롤러를 가져오는 코드입니다
    {
        return OwnerPawn->GetController();
    }

    /*Owner가 실제 APlayerController라면 → 컨트롤러 포인터 반환
      Owner가 실제 ACharacter라면 → nullptr 반환
      즉, 액터를 억지로 컨트롤러로 바꾸는 게 아니라, 실제 객체가 컨트롤러일 때만 안전하게 변환하는 검사
    */
    return Cast<AController>(Owner);
}