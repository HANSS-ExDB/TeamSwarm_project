// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatShoveComponent.generated.h"

class AActor;
class AController;
class UShoveRuleDataAsset;

/**
 * 입력 시 호출되는 밀치기 컴포넌트.
 * DA_ShoveRules의 ShoveRange/ShoveAngle로 전방 부채꼴 대상을 찾아
 * 서버 권한에서 IDamageable 대상에게 Push 피해를 전달한다.
 * 스태미나 차감은 플레이어 파트의 스태미나 API가 정해진 뒤 추가한다.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TEAMSWARM_PROJECT_API UCombatShoveComponent : public UActorComponent
{
    GENERATED_BODY()

public:

    UCombatShoveComponent();

    /**
     * 밀치기를 실행한다. 서버 권한, Owner, 데이터 에셋이 유효하고 쿨다운이 끝났을 때만 동작한다.
     * 피해를 전달한 대상 수를 반환한다. 실행 조건을 만족하지 않거나 쿨다운 중이면 0을 반환한다.
     */
    int32 ExecuteShove();

    /**
     * Owner 기준 전방 부채꼴(ShoveRange, ShoveAngle) 안에 있는 액터를 찾는다.
     * Owner 자신은 제외하고, 같은 액터는 한 번만 담는다.
     * 데이터가 유효하지 않거나 대상을 찾을 수 없으면 false를 반환한다.
     */
    bool bFindShoveTargets(TArray<AActor*>& OutTargets) const;

    /** 대상 액터가 Owner 기준 전방 부채꼴 각도 안에 있는지 판정한다. */
    bool bIsTargetInShoveCone(const AActor* InTarget) const;

protected:

    virtual void BeginPlay() override;

    /** 밀치기 밸런스 데이터(DA_ShoveRules). */
    UPROPERTY(EditDefaultsOnly, Category = "Combat|Shove")
    TObjectPtr<UShoveRuleDataAsset> ShoveRuleData;

private:
    /** ShoveRuleData가 설정되어 있고 수치가 유효한 범위인지 확인한다. */
    bool bIsShoveRuleDataValid() const;

    /** Owner에서 InstigatorController를 안전하게 가져온다. */
    AController* GetOwnerInstigatorController() const;

    /** 서버에서 다음 밀치기를 허용하는 월드 시간(초). 서버에서만 갱신된다. */
    double NextShoveAllowedTime = 0.0;
};