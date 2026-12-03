#pragma once

#include "CoreMinimal.h"
#include "Core/HBCharacterBase.h"
#include "GameplayTagContainer.h"
#include "Types/MonsterTypes.h"
#include "MonsterCharacter.generated.h"

class UMonsterDataAsset;

/**
 * 팀 코어 클래스(AHBCharacterBase)를 상속받는 몬스터 공통 베이스 캐릭터
 * MaxHealth, CurrentHealth 및 IDamageable 인터페이스는 부모 클래스에서 상속받습니다.
 */
UCLASS()
class TEAMSWARM_PROJECT_API AMonsterCharacter : public AHBCharacterBase
{
	GENERATED_BODY()

public:
	AMonsterCharacter();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaTime) override;

	// --- IDamageable 피격 처리 오버라이드 (AHBCharacterBase 상속) ---
	virtual void ApplyHordeDamage_Implementation(const FHordeDamageInfo& DamageInfo) override;

	// --- [Part 5 Horde 연동용] 군집 데이터 인계 및 오브젝트 풀 초기화 ---
	// 25m 안으로 들어온 군집 구조체 데이터를 넘겨받아 개체 상태를 동기화합니다.
	UFUNCTION(BlueprintCallable, Category = "Monster|Swarm")
	void InitializeFromSwarmData(const FMonsterSwarmData& SwarmData);

	// 30m 밖으로 이탈하거나 사망 후 오브젝트 풀로 반환될 때 상태를 초기화합니다.
	UFUNCTION(BlueprintCallable, Category = "Monster|Swarm")
	void ResetMonsterState();

	// AnimBP에서 상태 태그(Crawling, Burning, Electrified)를 조회할 때 사용
	UFUNCTION(BlueprintPure, Category = "Monster|State")
	const FGameplayTagContainer& GetActiveStateTags() const { return ActiveStateTags; }

	// 전방 부채꼴/구체 범위 내 플레이어에게 근접 공격 데미지를 가합니다. (BT 태스크 또는 AnimNotify 호출용)
	UFUNCTION(BlueprintCallable, Category = "Monster|Combat")
	void PerformMeleeAttack();

protected:
	virtual void BeginPlay() override;

	// 병종 스탯 데이터 에셋
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Data")
	TObjectPtr<UMonsterDataAsset> MonsterDataAsset;

	// 사지(Limb) 부위 누적 데미지 (40.0f 도달 시 크롤러 전환)
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Monster|Stats")
	float AccumulatedLimbDamage = 0.0f;

	// 크롤러 상태 여부 (복제 시 캡슐 높이 및 이동 속도 동기화)
	UPROPERTY(ReplicatedUsing = OnRep_IsCrawling, VisibleInstanceOnly, BlueprintReadOnly, Category = "Monster|State")
	bool bIsCrawling = false;

	// 화상 상태 여부 (복제 시 캐릭터 머티리얼 Emissive 파라미터 활성화용)
	UPROPERTY(ReplicatedUsing = OnRep_IsBurning, VisibleInstanceOnly, BlueprintReadOnly, Category = "Monster|State")
	bool bIsBurning = false;

	// 감전 경직 상태 여부
	UPROPERTY(ReplicatedUsing = OnRep_IsElectrified, VisibleInstanceOnly, BlueprintReadOnly, Category = "Monster|State")
	bool bIsElectrified = false;

	// ABP 및 타 시스템과 공유하는 표준 상태 태그 컨테이너
	UPROPERTY(Replicated, VisibleInstanceOnly, BlueprintReadOnly, Category = "Monster|State")
	FGameplayTagContainer ActiveStateTags;

private:
	// --- 상태이상 타이머 및 수치 ---
	float BurnRemainingTime = 0.0f;
	float BurnTickTimer = 0.0f;
	const float MaxBurnDuration = 4.0f;			// 화상 지속 시간
	const float BurnTickInterval = 0.5f;		// 화상 틱 주기
	const float BurnTickDamage = 15.0f;			// 틱당 데미지 (30.0f DPS)

	float ElectrifiedRemainingTime = 0.0f;
	float ShockImmunityRemainingTime = 0.0f;
	const float MaxElectrifiedDuration = 2.0f;	// 감전 경직 시간
	const float ShockImmunityWindow = 1.5f;		// 재감전 면역 시간

	const float PushKnockbackStrength = 600.0f;	// 플레이어 근접 밀치기(Shove) 넉백 강도

	// --- 내부 처리 함수 ---
	void ApplyPushKnockback(AActor* DamageCauser);
	void ApplyBurnStatus();
	void ApplyElectricStatus();
	void UpdateStatusEffects(float DeltaTime);
	void EnterCrawlingState();
	void UpdateMovementSpeed();
	void HandleDeath(const FHordeDamageInfo& LastDamageInfo);

	// --- 네트워크 복제 콜백 ---
	UFUNCTION()
	void OnRep_IsCrawling();

	UFUNCTION()
	void OnRep_IsBurning();

	UFUNCTION()
	void OnRep_IsElectrified();
};