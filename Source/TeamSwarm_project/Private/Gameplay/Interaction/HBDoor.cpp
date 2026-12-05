

#include "Gameplay/Interaction/HBDoor.h"
#include "Components/SceneComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"

// 생성자
AHBDoor::AHBDoor()
{
    // Tick 사용 허용, 시작 시 비활성화
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    // 고정된 루트 컴포넌트 생성
    SceneRoot = CreateDefaultSubobject<USceneComponent>(
        TEXT("SceneRoot")
    );

    SetRootComponent(SceneRoot);

    // 문 메시 컴포넌트 생성
    DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(
        TEXT("DoorMesh")
    );

    DoorMesh->SetupAttachment(SceneRoot);
    DoorMesh->SetMobility(EComponentMobility::Movable);

    // 상호작용 감지 영역 생성
    InteractionBox = CreateDefaultSubobject<UBoxComponent>(
        TEXT("InteractionBox")
    );

    InteractionBox->SetupAttachment(SceneRoot);

    // 상호작용 영역 기본 크기 설정
    InteractionBox->SetBoxExtent(
        FVector(50.0f, 50.0f, 100.0f)
    );

    // 물리 충돌 없이 충돌 검사만 허용
    InteractionBox->SetCollisionEnabled(
        ECollisionEnabled::QueryOnly
    );

    // 모든 충돌 채널 무시
    InteractionBox->SetCollisionResponseToAllChannels(
        ECR_Ignore
    );

    // Visibility 채널만 차단
    InteractionBox->SetCollisionResponseToChannel(
        ECC_Visibility,
        ECR_Block
    );

    // Overlap 이벤트 비활성화
    InteractionBox->SetGenerateOverlapEvents(false);
}

// 게임 시작 시 실행
void AHBDoor::BeginPlay()
{
    Super::BeginPlay();

    // 문의 초기 회전값 저장
    ClosedRotation = DoorMesh->GetComponentRotation();

    // 문이 열렸을 때의 회전값 계산
    OpenRotation = ClosedRotation;
    OpenRotation.Yaw += OpenAngle;

    // 초기 목표 회전값은 닫힌 상태
    TargetRotation = ClosedRotation;
}

// 상호작용 가능 여부 확인
bool AHBDoor::CanInteract_Implementation(
    APawn* Interactor) const
{
    return IsValid(Interactor);
}

// 실제 상호작용 실행
void AHBDoor::Interact_Implementation(
    APawn* Interactor)
{
    // 현재 문 상태 반전
    bIsOpen = !bIsOpen;

    if (bIsOpen)
    {
        // 열리는 회전값을 목표로 설정
        TargetRotation = OpenRotation;

        UE_LOG(LogTemp, Warning, TEXT("Door Opening"));
    }
    else
    {
        // 닫히는 회전값을 목표로 설정
        TargetRotation = ClosedRotation;

        UE_LOG(LogTemp, Warning, TEXT("Door Closing"));
    }

    // 문이 움직일 수 있도록 Tick 활성화
    SetActorTickEnabled(true); //F키를 눌러 상호작용이 실행되면 비활성화되어 있던 Tick을 활성화
}

void AHBDoor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // 현재 문의 회전값 가져오기
    FRotator CurrentRotation =
        DoorMesh->GetComponentRotation();

    // 목표 회전값까지 일정한 속도로 회전
    FRotator NewRotation = FMath::RInterpConstantTo(
        CurrentRotation,
        TargetRotation,
        DeltaTime,
        OpenSpeed
    );

    // 계산된 회전값 적용
    DoorMesh->SetWorldRotation(NewRotation);

    // 목표 회전값에 도달했는지 확인
    if (NewRotation.Equals(TargetRotation, 0.1f))
    {
        // 정확한 목표 회전값 적용
        DoorMesh->SetWorldRotation(TargetRotation);

        // 회전이 끝났으므로 Tick 비활성화
        SetActorTickEnabled(false);

        UE_LOG(LogTemp, Warning, TEXT("Door Movement Finished"));
    }
}

FText AHBDoor::GetInteractionText_Implementation() const
{
    if (bIsOpen)
    {
        return FText::FromString(TEXT("문 닫기"));
    }

    return FText::FromString(TEXT("문 열기"));
}