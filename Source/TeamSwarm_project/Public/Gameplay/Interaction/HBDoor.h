#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/Interactable.h"
#include "HBDoor.generated.h"

class UStaticMeshComponent;
class USceneComponent;
class UBoxComponent;

UCLASS()
class TEAMSWARM_PROJECT_API AHBDoor : public AActor, public IInteractable //액터 , 인터페이스 상속
{
    GENERATED_BODY()

public:
    AHBDoor();

    // 상호작용 가능 여부 확인
    virtual bool CanInteract_Implementation( //팀에서 만든 인터페이스가 BlueprintNativeEvent 방식이기 때문에 C++에서는 함수 이름 뒤에 _Implementation을 붙여 구현
        APawn* Interactor) const override;

    // 실제 상호작용 실행
    virtual void Interact_Implementation(
        APawn* Interactor) override;

    // 상호작용 UI 텍스트 반환
    virtual FText GetInteractionText_Implementation() const override;

protected:
    virtual void BeginPlay() override;

    virtual void Tick(float DeltaTime) override;

private:
    // 고정된 루트 컴포넌트
    UPROPERTY(VisibleAnywhere, Category = "Door")
    TObjectPtr<USceneComponent> SceneRoot;

    // 회전하는 문 메시
    UPROPERTY(VisibleAnywhere, Category = "Door")
    TObjectPtr<UStaticMeshComponent> DoorMesh;

    // 상호작용 감지 영역
    UPROPERTY(VisibleAnywhere, Category = "Interaction")
    TObjectPtr<UBoxComponent> InteractionBox;

    // 문이 열리는 각도
    UPROPERTY(EditAnywhere, Category = "Door")
    float OpenAngle = 90.0f;

    // 문 회전 속도 (초당 회전 각도)
    UPROPERTY(EditAnywhere, Category = "Door",
        meta = (ClampMin = "1.0"))
    float OpenSpeed = 90.0f;

    // 문의 목표 열림 상태
    bool bIsOpen = false;

    // 문이 닫혀 있을 때의 회전값
    FRotator ClosedRotation;

    // 문이 열려 있을 때의 회전값
    FRotator OpenRotation;

    // 문이 도달해야 하는 목표 회전값
    FRotator TargetRotation;
};