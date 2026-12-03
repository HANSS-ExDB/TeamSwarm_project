// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/MainHUDWidget.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "MainHUDWidget"

void UMainHUDWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 시작 상태: 일시 표시 요소는 숨기고 크로스헤어는 기본 간격으로
    HideHitMarker();
    HideDamageIndicator();
    SetReloading(false);
    SetADS(false);
    UpdateSpread(0.0f);
}

void UMainHUDWidget::NativeDestruct()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(HitMarkerTimerHandle);
        World->GetTimerManager().ClearTimer(DamageIndicatorTimerHandle);
    }

    Super::NativeDestruct();
}

void UMainHUDWidget::UpdateHealth(float InCurrent, float InMax)
{
    const float SafeMax = FMath::Max(InMax, 1.0f);
    const float Clamped = FMath::Clamp(InCurrent, 0.0f, SafeMax);

    if (HealthBar)
    {
        HealthBar->SetPercent(Clamped / SafeMax);
    }

    if (HealthText)
    {
        HealthText->SetText(FText::Format(
            LOCTEXT("HealthFormat", "{0} / {1}"),
            FText::AsNumber(FMath::CeilToInt(Clamped)),
            FText::AsNumber(FMath::CeilToInt(SafeMax))));
    }
}

void UMainHUDWidget::UpdateAmmo(int32 InCurrent, int32 InReserve)
{
    if (AmmoCurrentText)
    {
        AmmoCurrentText->SetText(FText::AsNumber(FMath::Max(InCurrent, 0)));
    }

    if (AmmoReserveText)
    {
        AmmoReserveText->SetText(FText::AsNumber(FMath::Max(InReserve, 0)));
    }
}

void UMainHUDWidget::SetReloading(bool bInReloading)
{
    if (ReloadIndicator)
    {
        ReloadIndicator->SetVisibility(bInReloading ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    }
}

void UMainHUDWidget::UpdateSpread(float InSpread)
{
    const float Offset = CrosshairBaseOffset + FMath::Max(InSpread, 0.0f) * SpreadToPixel;

    if (CrosshairTop)
    {
        CrosshairTop->SetRenderTranslation(FVector2D(0.0f, -Offset));
    }

    if (CrosshairBottom)
    {
        CrosshairBottom->SetRenderTranslation(FVector2D(0.0f, Offset));
    }

    if (CrosshairLeft)
    {
        CrosshairLeft->SetRenderTranslation(FVector2D(-Offset, 0.0f));
    }

    if (CrosshairRight)
    {
        CrosshairRight->SetRenderTranslation(FVector2D(Offset, 0.0f));
    }
}

void UMainHUDWidget::SetADS(bool bInADS)
{
    if (CrosshairRoot)
    {
        CrosshairRoot->SetVisibility(bInADS ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    }
}

void UMainHUDWidget::ShowHitMarker(EHUDHitMarkerType InType)
{
    if (!HitMarkerImage)
    {
        return;
    }

    FLinearColor Color = HitMarkerNormalColor;
    switch (InType)
    {
    case EHUDHitMarkerType::Headshot:
        Color = HitMarkerHeadshotColor;
        break;
    case EHUDHitMarkerType::Kill:
        Color = HitMarkerKillColor;
        break;
    default:
        break;
    }

    HitMarkerImage->SetColorAndOpacity(Color);
    HitMarkerImage->SetVisibility(ESlateVisibility::HitTestInvisible);

    // 연속 히트 시 타이머를 다시 걸어 표시 시간을 연장
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(HitMarkerTimerHandle, this, &UMainHUDWidget::HideHitMarker, HitMarkerDuration, false);
    }
}

void UMainHUDWidget::ShowDamageIndicator()
{
    if (!DamageIndicator)
    {
        return;
    }

    DamageIndicator->SetVisibility(ESlateVisibility::HitTestInvisible);

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(DamageIndicatorTimerHandle, this, &UMainHUDWidget::HideDamageIndicator, DamageIndicatorDuration, false);
    }
}

void UMainHUDWidget::HideHitMarker()
{
    if (HitMarkerImage)
    {
        HitMarkerImage->SetVisibility(ESlateVisibility::Collapsed);
    }
}

void UMainHUDWidget::HideDamageIndicator()
{
    if (DamageIndicator)
    {
        DamageIndicator->SetVisibility(ESlateVisibility::Collapsed);
    }
}

#undef LOCTEXT_NAMESPACE
