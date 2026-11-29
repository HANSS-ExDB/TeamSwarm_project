#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "TeamSwarm_project/DataTypes/MonsterTypes.h"
#include "CombatDamageable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UCombatDamageable : public UInterface
{
	GENERATED_BODY()
};

/**
 * 데미지를 입을 수 있는 모든 액터(몬스터, 플레이어, 피라미드 지지대 등)가 구현하는 인터페이스
 */
class TEAMSWARM_PROJECT_API ICombatDamageable
{
	GENERATED_BODY()

public:
	// 서버 권한(HasAuthority)에서 호출되어 실제 체력 차감 및 상태이상을 처리합니다.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Combat")
	void ApplyCombatDamage(const FCombatDamageInfo& DamageInfo);
};