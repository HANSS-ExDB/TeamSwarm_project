// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/HUD/HUDManager.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "UI/Widgets/MainHUDWidget.h"


DEFINE_LOG_CATEGORY_STATIC(LogHUDManager, Log, All);

AHUDManager::AHUDManager()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AHUDManager::BeginPlay()
{
    Super::BeginPlay();

    CreateMainHUDWidget();
}

void AHUDManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (MainHUDWidget)
    {
        MainHUDWidget->RemoveFromParent();
        MainHUDWidget = nullptr;
    }

    Super::EndPlay(EndPlayReason);
}

void AHUDManager::CreateMainHUDWidget()
{
    APlayerController* OwningPC = GetOwningPlayerController();
    if (!OwningPC || !OwningPC->IsLocalController())
    {
        return;
    }

    if (!MainHUDWidgetClass)
    {
        UE_LOG(LogHUDManager, Warning, TEXT("%s: MainHUDWidgetClass가 지정되지 않았습니다."), *GetName());
        return;
    }

    MainHUDWidget = CreateWidget<UMainHUDWidget>(OwningPC, MainHUDWidgetClass);
    if (MainHUDWidget)
    {
        MainHUDWidget->AddToViewport();
    }
}

void AHUDManager::HUDTestHealth(float InCurrent, float InMax)
{
    if (MainHUDWidget)
    {
        MainHUDWidget->UpdateHealth(InCurrent, InMax);
    }
}

void AHUDManager::HUDTestAmmo(int32 InCurrent, int32 InReserve)
{
    if (MainHUDWidget)
    {
        MainHUDWidget->UpdateAmmo(InCurrent, InReserve);
    }
}

void AHUDManager::HUDTestReload(bool bInReloading)
{
    if (MainHUDWidget)
    {
        MainHUDWidget->SetReloading(bInReloading);
    }
}

void AHUDManager::HUDTestSpread(float InSpread)
{
    if (MainHUDWidget)
    {
        MainHUDWidget->UpdateSpread(InSpread);
    }
}

void AHUDManager::HUDTestADS(bool bInADS)
{
    if (MainHUDWidget)
    {
        MainHUDWidget->SetADS(bInADS);
    }
}

void AHUDManager::HUDTestHit(int32 InType)
{
    if (MainHUDWidget)
    {
        const int32 ClampedType = FMath::Clamp(InType, 0, 2);
        MainHUDWidget->ShowHitMarker(static_cast<EHUDHitMarkerType>(ClampedType));
    }
}

void AHUDManager::HUDTestDamage()
{
    if (MainHUDWidget)
    {
        MainHUDWidget->ShowDamageIndicator();
    }
}
