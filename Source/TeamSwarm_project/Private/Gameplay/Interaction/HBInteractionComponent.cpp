
#include "Gameplay/Interaction/HBInteractionComponent.h"
#include "Interfaces/Interactable.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"

UHBInteractionComponent::UHBInteractionComponent()
{
    PrimaryComponentTick.bCanEverTick = true; // 매 프레임 실행되는 Tick 기능 사용
}

void UHBInteractionComponent::BeginPlay()
{
    Super::BeginPlay();
}

void UHBInteractionComponent::TickComponent(
    float DeltaTime,
    ELevelTick TickType,  //현재 Tick의 실행 유형
    FActorComponentTickFunction* ThisTickFunction) // 현재 컴포넌트의 Tick 실행 정보에 대한 포인터
{
    Super::TickComponent(     //부모 함수 호출
        DeltaTime,
        TickType,
        ThisTickFunction
    );

    FindInteractable(); //대상 탐색 함수 호출 -> 헤더 부분 정의
}

void UHBInteractionComponent::FindInteractable() // 상호작용 가능한 대상 찾기
{
    APawn* OwnerPawn = Cast<APawn>(GetOwner());

    if (!OwnerPawn || !OwnerPawn->IsLocallyControlled())    //탐색할 수 없는 상태가 되었을 때 이전 대상이 남아 있는 것을 방지하기 위한 코드
    {
        CurrentInteractable = nullptr;
        return;
    }

    // 캐릭터 기준 탐색 시작 위치
    FVector Start = OwnerPawn->GetActorLocation();
    Start.Z += 50.0f;

    // 컨트롤러의 회전 정보 가져오기
    FRotator ViewRotation = OwnerPawn->GetControlRotation();

    // 상하 회전 및 기울기 제거
    ViewRotation.Roll = 0.0f;

    // 카메라의 좌우 방향으로 탐색
    FVector End = Start + ViewRotation.Vector() * InteractionDistance;

    // 충돌 검사 결과를 저장하는 구조체
    FHitResult HitResult;

    // 충돌 검사 추가 설정
    FCollisionQueryParams QueryParams;

    // 자기 자신은 충돌 검사에서 제외
    QueryParams.AddIgnoredActor(GetOwner());

    // 직선 충돌 검사
    bool bHit = GetWorld()->LineTraceSingleByChannel(
        HitResult,
        Start,
        End,
        ECC_Visibility,
        QueryParams
    );

   
    AActor* HitActor = HitResult.GetActor();  //충돌한 액터를 HitActor라는 지역 변수에 저장

    // 상호작용 가능한 인터페이스를 구현했는지 확인
    if (bHit && IsValid(HitActor) &&
        HitActor->GetClass()->ImplementsInterface(UInteractable::StaticClass()))
    {
        CurrentInteractable = HitActor;
    }
    else                // 이제 일반 벽이나 바닥은 충돌하더라도 CurrentInteractable에 저장되지 않아
    {
        CurrentInteractable = nullptr;
    }

    // DebugTrace 표시
    if (bShowDebugTrace)
    {
        DrawDebugLine(
            GetWorld(),
            Start,
            bHit ? HitResult.ImpactPoint : End,
            bHit ? FColor::Green : FColor::Red,
            false,
            0.0f,
            0,
            5.0f
        );

        DrawDebugSphere(
            GetWorld(),
            bHit ? HitResult.ImpactPoint : End,
            10.0f,
            12,
            bHit ? FColor::Green : FColor::Red,
            false,
            0.0f
        );
    }
}

void UHBInteractionComponent::TryInteract()
{
    // 컴포넌트를 소유한 Pawn 가져오기
    APawn* OwnerPawn = Cast<APawn>(GetOwner());

    // 소유자 유효성 및 로컬 조종 여부 확인
    if (!IsValid(OwnerPawn) || !OwnerPawn->IsLocallyControlled())
    {
        return;
    }

    // 입력 시점의 탐색 대상 갱신
    FindInteractable();

    // 현재 상호작용 대상 가져오기
    AActor* Target = CurrentInteractable.Get();

    // 상호작용 대상 유효성 확인
    if (!IsValid(Target))
    {
        UE_LOG(LogTemp, Warning, TEXT("No Interactable Target"));
        return;
    }

    // 현재 상호작용이 가능한 상태인지 확인
    if (!IInteractable::Execute_CanInteract(Target, OwnerPawn))
    {
        UE_LOG(LogTemp, Warning, TEXT("Cannot Interact"));
        return;
    }

    // 상호작용 실행 대상 출력
    UE_LOG(LogTemp, Warning, TEXT("Interact : %s"), *Target->GetName());

    // 실제 상호작용 실행
    IInteractable::Execute_Interact(Target, OwnerPawn);


}

bool UHBInteractionComponent::HasInteractableTarget() const
{
    // 컴포넌트를 소유한 Pawn 가져오기
    APawn* OwnerPawn = Cast<APawn>(GetOwner());

    // 현재 감지한 상호작용 대상 가져오기
    AActor* Target = CurrentInteractable.Get();

    // 소유자 및 대상 유효성 확인
    if (!IsValid(OwnerPawn) ||
        !OwnerPawn->IsLocallyControlled() ||
        !IsValid(Target))
    {
        return false;
    }

    // 상호작용 인터페이스 구현 여부 확인
    if (!Target->GetClass()->ImplementsInterface(
        UInteractable::StaticClass()))
    {
        return false;
    }

    // 실제 상호작용 가능 여부 반환
    return IInteractable::Execute_CanInteract(
        Target, OwnerPawn
    );
}

FText UHBInteractionComponent::GetCurrentInteractionText() const
{
    AActor* Target = CurrentInteractable.Get();

    if (!IsValid(Target))
    {
        return FText::GetEmpty();
    }

    if (!Target->GetClass()->ImplementsInterface(
        UInteractable::StaticClass()))
    {
        return FText::GetEmpty();
    }

    return IInteractable::Execute_GetInteractionText(Target);
}
