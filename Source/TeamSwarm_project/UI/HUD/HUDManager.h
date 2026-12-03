// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "HUDManager.generated.h"

class UMainHUDWidget;

/*
로컬 플레이어의 메인 HUD를 소유하는 HUD 클래스.
BeginPlay에서 UMainHUDWidget을 생성해 뷰포트에 추가하고, EndPlay에서 제거한다.
*/
UCLASS()
class TEAMSWARM_PROJECT_API AHUDManager : public AHUD
{
    GENERATED_BODY()

public:
    AHUDManager();

    UFUNCTION(BlueprintPure, Category = "UI")
    UMainHUDWidget* GetMainHUDWidget() const
    {
        return MainHUDWidget;
    }

    // ---- 테스트용 콘솔 명령 (다른 파트 연동 전 더미 확인용, ` 키 콘솔에서 입력) ----
    UFUNCTION(Exec)
    void HUDTestHealth(float InCurrent, float InMax = 100.0f);

    UFUNCTION(Exec)
    void HUDTestAmmo(int32 InCurrent, int32 InReserve);

    UFUNCTION(Exec)
    void HUDTestReload(bool bInReloading);

    UFUNCTION(Exec)
    void HUDTestSpread(float InSpread);

    UFUNCTION(Exec)
    void HUDTestADS(bool bInADS);

    // 0 = Normal, 1 = Headshot, 2 = Kill
    UFUNCTION(Exec)
    void HUDTestHit(int32 InType);

    UFUNCTION(Exec)
    void HUDTestDamage();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    // 생성할 메인 HUD 위젯 클래스 (WBP_MainHUD 지정)
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
    TSubclassOf<UMainHUDWidget> MainHUDWidgetClass;

private:
    void CreateMainHUDWidget();

    UPROPERTY(Transient)
    TObjectPtr<UMainHUDWidget> MainHUDWidget;
};
