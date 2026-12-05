#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/Interactable.h"
#include "HBItemBase.generated.h"

class UStaticMeshComponent;
class UBoxComponent;

UCLASS()
class TEAMSWARM_PROJECT_API AHBItemBase : public AActor, public IInteractable
{
    GENERATED_BODY()

public:
    AHBItemBase();

    virtual bool CanInteract_Implementation(
        APawn* Interactor) const override;

    virtual void Interact_Implementation(
        APawn* Interactor) override;

    virtual FText GetInteractionText_Implementation()
        const override;

protected:

    UPROPERTY(VisibleAnywhere, Category = "Item")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, Category = "Item") 
    TObjectPtr<UStaticMeshComponent> ItemMesh;

    UPROPERTY(VisibleAnywhere, Category = "Item")
    TObjectPtr<UBoxComponent> InteractionBox;

    UPROPERTY(EditAnywhere, Category = "Item")    // 블루 프린트 디테일 패널에서 아이템의 이름
    FText ItemName;

    UPROPERTY(EditAnywhere, Category = "Item",    // 아이템의 수량을 직접 설정할수 있음
        meta = (ClampMin = "1"))                  // 수량을 1 미만으로 설정하지 못하도록 제어
    int32 ItemAmount = 1;

    virtual bool ApplyItemEffect(APawn* Interactor);    // bool 아이템 효과 적용에 성공했을 때만 아이템을 제거하기 위해
};