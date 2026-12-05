// Fill out your copyright notice in the Description page of Project Settings.


#include "Combat/Components/CombatShoveComponent.h"

#include "CollisionQueryParams.h"
#include "Combat/DataAssets/ShoveRuleDataAsset.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/Damageable.h"
#include "Types/HordeTypes.h"

DEFINE_LOG_CATEGORY_STATIC(LogCombatShove, Log, All);

// Sets default values for this component's properties
UCombatShoveComponent::UCombatShoveComponent()
{
    // 밀치기는 입력 시에만 실행되므로 Tick을 사용하지 않는다.
    PrimaryComponentTick.bCanEverTick = false;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}


void UCombatShoveComponent::BeginPlay()
{
    Super::BeginPlay();
}

int32 UCombatShoveComponent::ExecuteShove()
{
    // 실제 피해 전달은 서버 권한에서만 진행한다.
	AActor* Owner = GetOwner();                        // Owner는 밀치기 입력을 발생시킨 액터이다.
	if (!IsValid(Owner) || !Owner->HasAuthority())     // 유효한 오너 또는 서버 권한이 없거나 아니면 함수를 종료합니다.
    {
        return 0;
    }

    if (!bIsShoveRuleDataValid())
    {
        return 0;
    }

	UWorld* World = GetWorld();                         // 현재 게임 월드를 가져옵니다.
    if (World == nullptr)
    {
        return 0;
    }

    // 쿨다운 중이면 대상을 처리하지 않는다.
	const double CurrentTime = World->GetTimeSeconds(); // 현재 게임 월드의 시간(초)을 가져옵니다.
	if (CurrentTime < NextShoveAllowedTime)             // 쿨다운이 끝나지 않았으면 함수를 종료합니다.
    {
        return 0;
    }

    
	NextShoveAllowedTime = CurrentTime + ShoveRuleData->ShoveCooldown;    // 다음밀치기 = 현재시간 + 쿨다운시간

    // TODO: 플레이어 파트의 스태미나 API가 정해지면 ShoveStaminaCost 차감과
    //       LowStaminaKnockbackRatio 적용을 여기에 추가한다.

	TArray<AActor*> Targets;    // 밀치기 대상 액터를 담을 배열입니다.
    if (!bFindShoveTargets(Targets))
    {
        return 0;
    }

	AController* InstigatorController = GetOwnerInstigatorController();    // Owner에서 InstigatorController를 안전하게 가져옵니다.
	int32 AppliedCount = 0;                                                // 피해를 전달한 대상 수를 카운트합니다.

    for (AActor* Target : Targets)
    {
		if (!IsValid(Target) || !Target->GetClass()->ImplementsInterface(UDamageable::StaticClass()))    // 대상이 유효하지 않거나 IDamageable을 구현하지 않은 경우에는 건너뜁니다.
        {
            continue;
        }

        FHordeDamageInfo DamageInfo;
        DamageInfo.BaseDamage = ShoveRuleData->ShoveDamage;
        DamageInfo.HitZone = EHitZone::Body;
        DamageInfo.StatusEffect = EStatusEffectType::Push;
        DamageInfo.DamageCauser = Owner;
        DamageInfo.InstigatorController = InstigatorController;
        DamageInfo.bIsFriendlyFire = false;

        // Core/Network 파트와 확인해야합니다
		IDamageable::Execute_ApplyHordeDamage(Target, DamageInfo);    // IDamageable 인터페이스를 통해 대상에게 피해를 전달합니다.
        ++AppliedCount;
    }

    return AppliedCount;
}

bool UCombatShoveComponent::bFindShoveTargets(TArray<AActor*>& OutTargets) const
{
	OutTargets.Reset();    // 이전 밀치기 대상  초기화합니다.

    const AActor* Owner = GetOwner();
    if (!IsValid(Owner) || !bIsShoveRuleDataValid())
    {
        return false;
    }

    UWorld* World = GetWorld();
    if (World == nullptr)
    {
        return false;
    }

    // ShoveRange 반경의 구체로 주변 후보를 먼저 수집한다.
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CombatShoveOverlap), false, Owner);                // Owner 자신은 겹치기 검사에서 제외합니다.
    FCollisionObjectQueryParams ObjectQueryParams;                                                        // 겹침 검사에 사용할 오브젝트 타입 목록
    ObjectQueryParams.AddObjectTypesToQuery(ECC_Pawn);                                                    // Pawn 오브젝트 타입을 검색 대상으로 추가
    const FCollisionShape SphereShape = FCollisionShape::MakeSphere(ShoveRuleData->ShoveRange);           // ShoveRange 반경의 구체 생성합니다

	TArray<FOverlapResult> OverlapResults;                                                                                                    // 겹친 결과를 담을 배열입니다.
	World->OverlapMultiByObjectType(OverlapResults, Owner->GetActorLocation(), FQuat::Identity, ObjectQueryParams, SphereShape, QueryParams); // Owner 위치를 중심으로 ShoveRange 반경의 구체와 겹치는 동적 오브젝트를 모두 수집합니다.


	TSet<const AActor*> ProcessedActors; // 같은 액터는 한 번만 처리합니다.

    for (const FOverlapResult& OverlapResult : OverlapResults)
    {
		AActor* Candidate = OverlapResult.GetActor();    // 겹친 결과에서 후보 액터를 가져옵니다.
		if (!IsValid(Candidate) || Candidate == Owner)   // 후보가 유효하지 않거나 Owner 자신이면 건너뜁니다.
        {
            continue;
        }

		if (ProcessedActors.Contains(Candidate))        // 이미 처리한 액터이면 건너뜁니다.
        {
            continue;
        }

		ProcessedActors.Add(Candidate);                // 새로운 액터를 집합에 추가합니다.


		if (bIsTargetInShoveCone(Candidate))           // 후보가 Owner 기준 전방 부채꼴 안에 있으면 OutTargets에 추가합니다.
        {
            OutTargets.Add(Candidate);
        }
    }

	return OutTargets.Num() > 0;                      // OutTargets에 하나 이상의 대상이 있으면 true를 반환합니다.
}

bool UCombatShoveComponent::bIsTargetInShoveCone(const AActor* InTarget) const
{
	const AActor* Owner = GetOwner(); // Owner는 밀치기 입력을 발생시킨 액터입니다.
	if (!IsValid(Owner) || !IsValid(InTarget) || InTarget == Owner || !bIsShoveRuleDataValid())            // Owner 또는 대상이 유효하지 않거나 대상이 Owner 자신이면 false를 반환합니다.
    {
        return false;
    }

	const FVector ToTarget = (InTarget->GetActorLocation() - Owner->GetActorLocation()).GetSafeNormal2D(); // Owner 위치에서 대상 위치로 향하는 단위 벡터를 계산합니다.
	if (ToTarget.IsNearlyZero())                                                                           // 대상이 Owner와 같은 위치에 겹쳐 있으면 부채꼴 안으로 취급합니다.
    {
        return true;
    }

	const FVector Forward = Owner->GetActorForwardVector().GetSafeNormal2D();                              // Owner의 전방 벡터를 2D 단위 벡터로 가져옵니다.
	if (Forward.IsNearlyZero())                                                                            // Owner의 전방 벡터가 유효하지 않으면 false를 반환합니다.
    {
        return false;
    }


	const float HalfAngleRadians = FMath::DegreesToRadians(ShoveRuleData->ShoveAngle * 0.5f);              // ShoveAngle 전체 각도의 절반을 구해 정면 기준 좌우 허용 각도로 만든 뒤, 라디안으로 변환한다.
	const float MinDot = FMath::Cos(HalfAngleRadians);                                                     // 허용 각도를 부채꼴 내부 판별에 사용할 최소 Dot 값으로 변환한다.

    return FVector::DotProduct(Forward, ToTarget) >= MinDot;                                               // 정면 방향과 대상 방향의 Dot 값을 비교해, 대상이 밀치기 부채꼴 안에 있는지 반환한다.
}

bool UCombatShoveComponent::bIsShoveRuleDataValid() const
{
    if (!IsValid(ShoveRuleData))
    {
        UE_LOG(LogCombatShove, Warning, TEXT("bIsShoveRuleDataValid: ShoveRuleData is not set on %s."), *GetName());
        return false;
    }

    const float ShoveRange = ShoveRuleData->ShoveRange;
    const float ShoveAngle = ShoveRuleData->ShoveAngle;
    const float ShoveDamage = ShoveRuleData->ShoveDamage;
    const float ShoveCooldown = ShoveRuleData->ShoveCooldown;

	if (!FMath::IsFinite(ShoveRange) || ShoveRange <= 0.0f)                       // ShoveRange는 유한하고 0보다 커야 한다.
    {
        UE_LOG(LogCombatShove, Warning, TEXT("bIsShoveRuleDataValid: ShoveRange must be greater than 0 in %s."), *ShoveRuleData->GetName());
        return false;
    }

	if (!FMath::IsFinite(ShoveAngle) || ShoveAngle < 0.0f || ShoveAngle > 180.0f) // ShoveAngle은 유한하고 [0, 180] 범위에 있어야 한다.
    {
        UE_LOG(LogCombatShove, Warning, TEXT("bIsShoveRuleDataValid: ShoveAngle must be within [0, 180] in %s."), *ShoveRuleData->GetName());
        return false;
    }

	if (!FMath::IsFinite(ShoveDamage) || ShoveDamage < 0.0f)                     // ShoveDamage는 유한하고 0 이상이어야 한다.
    {
        UE_LOG(LogCombatShove, Warning, TEXT("bIsShoveRuleDataValid: Invalid ShoveDamage in %s."), *ShoveRuleData->GetName());
        return false;
    }

	if (!FMath::IsFinite(ShoveCooldown) || ShoveCooldown < 0.0f)                 // ShoveCooldown은 유한하고 0 이상이어야 한다.
    {
        UE_LOG(LogCombatShove, Warning, TEXT("bIsShoveRuleDataValid: ShoveCooldown must be a finite value of 0 or greater in %s."), *ShoveRuleData->GetName());
        return false;
    }

    const float ShoveStaminaCost = ShoveRuleData->ShoveStaminaCost;
    const float LowStaminaKnockbackRatio = ShoveRuleData->LowStaminaKnockbackRatio;

    
    if (!FMath::IsFinite(ShoveStaminaCost) || ShoveStaminaCost < 0.0f)           // 밀치기 스태미나 비용은 유한한 0 이상의 값이어야 한다
    {
        UE_LOG(LogCombatShove, Warning, TEXT("bIsShoveRuleDataValid: ShoveStaminaCost must be a finite value of 0 or greater in %s."), *ShoveRuleData->GetName());
        return false;
    }

    
    if (!FMath::IsFinite(LowStaminaKnockbackRatio) || LowStaminaKnockbackRatio < 0.0f || LowStaminaKnockbackRatio > 1.0f) // 스태미나가 0일 때의 넉백 배율은 유한한 [0, 1] 범위의 값이어야 한다.
    {
        UE_LOG(LogCombatShove, Warning, TEXT("bIsShoveRuleDataValid: LowStaminaKnockbackRatio must be a finite value within [0, 1] in %s."), *ShoveRuleData->GetName());
        return false;
    }

    return true;
}

AController* UCombatShoveComponent::GetOwnerInstigatorController() const
{
	AActor* Owner = GetOwner();                                               // Owner는 밀치기 입력을 발생시킨 액터입니다.
    if (!IsValid(Owner))
    {
        return nullptr;
    }

	if (AController* InstigatorController = Owner->GetInstigatorController()) // Owner의 InstigatorController가 유효하면 반환합니다.
    {
        return InstigatorController;
    }

	if (const APawn* OwnerPawn = Cast<APawn>(Owner))                          // Owner가 Pawn이면 Pawn의 Controller를 반환합니다.
    {
        return OwnerPawn->GetController();
    }

	return Cast<AController>(Owner);                                          // Owner가 Controller이면 Controller를 반환합니다. 아니면 nullptr을 반환합니다.
}