// 플레이어와 몬스터 공용 캐릭터 베이스. 체력과 조준 상태를 복제한다.
// 체력 변경은 서버에서 SetHealth / ApplyHordeDamage 로 하고, 화면 갱신은 OnHealthChanged 를 구독한다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interfaces/Damageable.h"
#include "HBCharacterBase.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnHealthChangedSignature, AHBCharacterBase*, Character, float, CurrentHealth, float, MaxHealth);

UCLASS()
class TEAMSWARM_PROJECT_API AHBCharacterBase : public ACharacter, public IDamageable
{
	GENERATED_BODY()

public:
	AHBCharacterBase();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 다른 파트 코드가 직접 읽고 쓰고 있어 공개 상태를 유지한다.
	// 새 코드에서는 서버에서 SetHealth 를 쓰면 호스트 화면 이벤트까지 처리된다.

	UPROPERTY(ReplicatedUsing = OnRep_Health, EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxHealth = 100.0f;

	UPROPERTY(ReplicatedUsing = OnRep_Health, BlueprintReadWrite, Category = "Stats")
	float CurrentHealth = 100.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Combat")
	bool bIsAiming = false;

	/** 체력이 바뀔 때 (서버와 클라이언트 모두) */
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnHealthChangedSignature OnHealthChanged;

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SetAiming(bool bNewAiming);

	UFUNCTION(Server, Reliable)
	void Server_SetAiming(bool bNewAiming);

	/** 서버 전용. 체력을 설정하고 0 이 되면 OnHealthDepleted 를 호출한다 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats")
	void SetHealth(float NewHealth);

	UFUNCTION(BlueprintPure, Category = "Stats")
	bool IsHealthDepleted() const { return CurrentHealth <= 0.0f; }

	virtual void ApplyHordeDamage_Implementation(const FHordeDamageInfo& DamageInfo) override;

protected:
	UFUNCTION()
	void OnRep_Health();

	/**
	 * 서버에서 체력이 0 이 된 순간 1회 호출.
	 * 기본 동작: 플레이어(AHBPlayerState 보유)면 GameMode 에 다운 처리를 맡긴다. 몬스터는 재정의해서 사용.
	 */
	virtual void OnHealthDepleted(const FHordeDamageInfo& DamageInfo);
};
