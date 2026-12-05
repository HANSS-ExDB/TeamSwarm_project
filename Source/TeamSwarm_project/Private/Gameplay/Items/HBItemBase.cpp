#include "Gameplay/Items/HBItemBase.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Pawn.h"

AHBItemBase::AHBItemBase()
{
    PrimaryActorTick.bCanEverTick = false;      // 문과 다르게 현재 아이템은 매 프레임 실행해야 할 필요없음

    // 아이템의 기준 컴포넌트
    SceneRoot = CreateDefaultSubobject<USceneComponent>(
        TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    // 아이템 외형
    ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(
        TEXT("ItemMesh"));
    ItemMesh->SetupAttachment(SceneRoot);
    ItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // 상호작용 감지 영역
    InteractionBox = CreateDefaultSubobject<UBoxComponent>(
        TEXT("InteractionBox"));
    InteractionBox->SetupAttachment(SceneRoot);
    InteractionBox->SetBoxExtent(FVector(40.0f));   // 나중에 아이템 크기에 맞춰 블루프린트에서 조절하면됨

    InteractionBox->SetCollisionEnabled(
        ECollisionEnabled::QueryOnly);

    InteractionBox->SetCollisionResponseToAllChannels(
        ECR_Ignore);

    InteractionBox->SetCollisionResponseToChannel(
        ECC_Visibility, ECR_Block);

    ItemName = FText::FromString(TEXT("아이템"));
}

bool AHBItemBase::CanInteract_Implementation(
    APawn* Interactor) const
{
    return IsValid(Interactor) && !IsActorBeingDestroyed();
}

void AHBItemBase::Interact_Implementation(APawn* Interactor)
{
    if (!IInteractable::Execute_CanInteract(this, Interactor))
    {
        return;
    }

    if (ApplyItemEffect(Interactor))
    {
        Destroy();
    }
}

FText AHBItemBase::GetInteractionText_Implementation() const
{
    return FText::Format(
        NSLOCTEXT("HBItem", "PickupText", "{0} 획득"),
        ItemName);
}

bool AHBItemBase::ApplyItemEffect(APawn* Interactor)
{
    UE_LOG(LogTemp, Warning,
        TEXT("Pickup : %s / Amount : %d"),
        *ItemName.ToString(), ItemAmount);

    return true;
}
