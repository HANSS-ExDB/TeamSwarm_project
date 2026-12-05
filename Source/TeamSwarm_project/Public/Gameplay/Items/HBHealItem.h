// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Gameplay/Items/HBItemBase.h"
#include "HBHealItem.generated.h"

// 플레이어의 체력을 회복시키는 아이템 클래스
UCLASS()
class TEAMSWARM_PROJECT_API AHBHealItem : public AHBItemBase
{
    GENERATED_BODY()

public:
    // 생성자
    AHBHealItem();

protected:
    // 부모 클래스의 아이템 효과 적용 함수 재정의
    virtual bool ApplyItemEffect(APawn* Interactor) override;
};