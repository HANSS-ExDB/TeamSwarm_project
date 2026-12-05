// Fill out your copyright notice in the Description page of Project Settings.


#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HBInteractionComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TEAMSWARM_PROJECT_API UHBInteractionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UHBInteractionComponent();

    // 상호작용 실행
    UFUNCTION(BlueprintCallable, Category = "Interaction") 
    void TryInteract();

    UFUNCTION(BlueprintPure, Category = "Interaction")
    FText GetCurrentInteractionText() const;

    // 현재 상호작용 가능 여부 반환
    UFUNCTION(BlueprintPure, Category = "Interaction")
    bool HasInteractableTarget() const;

protected:
    virtual void BeginPlay() override;

public:
    virtual void TickComponent(
        float DeltaTime,
        ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction
    ) override;

private:
    // 최대 상호작용 탐색 거리 
    UPROPERTY(EditAnywhere, Category = "Interaction") //에디터에서도 언제든 수정할수 있게 설정
    float InteractionDistance = 300.0f;    //최대 탐색 거리 / 언리얼 기준 3m

    // 디버그 선 표시 여부
    UPROPERTY(EditAnywhere, Category = "Interaction") 
    bool bShowDebugTrace = true; 

    // 상호작용 대상 탐색 함수
    void FindInteractable();
    
    // 현재 감지한 대상
    UPROPERTY()                                         // 언리얼의 프로퍼티 시스템에 등록
    TObjectPtr<AActor> CurrentInteractable = nullptr;   // UE5에서 사용하는 UObject 참조용 포인터 타입 
};