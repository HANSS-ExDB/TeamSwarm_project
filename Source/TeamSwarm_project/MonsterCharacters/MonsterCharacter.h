#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "TeamSwarm_project/Interfaces/CombatDamageable.h"
#include "TeamSwarm_project/DataTypes/MonsterTypes.h"
#include "MonsterCharacter.generated.h"

class UMonsterDataAsset;

UCLASS()
class TEAMSWARM_PROJECT_API AMonsterCharacter : public ACharacter, public ICombatDamageable
{
	GENERATED_BODY()

public:
	AMonsterCharacter();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaTime) override;

	// --- ICombatDamageable 인터페이스 구현 ---
	virtual void ApplyCombatDamage_Implementation(const FCombatDamageInfo& DamageInfo) override;

	// --- [Part 5 Horde 연동용] 군집 데이터 인계 및 오브젝트 풀 초기화 ---
	// 25m 안으로 들어온 군집 구조체 데이터를 넘겨받아 개체 상태를 동기화합니다.[cite: 5, 13, 31]
	UFUNCTION(BlueprintCallable, Category = "Monster|Swarm")
	void InitializeFromSwarmData(const FMonsterSwarmData& SwarmData);

	// 30m 밖으로 이탈하거나 사망 후 오브젝트 풀로 반환될 때 상태를 초기화합니다.[cite: 31, 32]
	UFUNCTION(BlueprintCallable, Category = "Monster|Swarm")
	void ResetMonsterState();

	// AnimBP에서 상태 태그(Crawling, Electrified 등)를 조회할 때 사용[cite: 11]
	UFUNCTION(BlueprintPure, Category = "Monster|State")
	const FGameplayTagContainer& GetActiveStateTags() const { return ActiveStateTags; }

protected:
	virtual void BeginPlay() override;

	// 병종 스탯 데이터 에셋[cite: 23]
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Data")
	TObjectPtr<UMonsterDataAsset> MonsterDataAsset;

	// 현재 체력 (서버 권한 연산 후 클라이언트 복제)[cite: 11]
	UPROPERTY(ReplicatedUsing = OnRep_CurrentHP, VisibleInstanceOnly, BlueprintReadOnly, Category = "Monster|Stats")
	float CurrentHP = 100.0f;

	// 다리 부위 누적 데미지 (40.0f 도달 시 크롤러 전환)[cite: 2, 23]
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Monster|Stats")
	float AccumulatedLegDamage = 0.0f;

	// 크롤러 상태 여부 (복제 시 캡슐 높이 및 이동 속도 동기화)[cite: 2, 11]
	UPROPERTY(ReplicatedUsing = OnRep_IsCrawling, VisibleInstanceOnly, BlueprintReadOnly, Category = "Monster|State")
	bool bIsCrawling = false;

	// 화상 상태 여부 (복제 시 캐릭터 머티리얼 Emissive 파라미터 활성화용)[cite: 5]
	UPROPERTY(ReplicatedUsing = OnRep_IsBurning, VisibleInstanceOnly, BlueprintReadOnly, Category = "Monster|State")
	bool bIsBurning = false;

	// 감전 경직 상태 여부[cite: 5]
	UPROPERTY(ReplicatedUsing = OnRep_IsElectrified, VisibleInstanceOnly, BlueprintReadOnly, Category = "Monster|State")
	bool bIsElectrified = false;

	// ABP 및 타 시스템과 공유하는 표준 상태 태그 컨테이너[cite: 11]
	UPROPERTY(Replicated, VisibleInstanceOnly, BlueprintReadOnly, Category = "Monster|State")
	FGameplayTagContainer ActiveStateTags;

private:
	// --- 상태이상 타이머 및 수치 (명세서 확정값) ---
	float BurnRemainingTime = 0.0f;
	float BurnTickTimer = 0.0f;
	const float MaxBurnDuration = 4.0f;			// 화상 지속 시간[cite: 4]
	const float BurnTickInterval = 0.5f;		// 화상 틱 주기[cite: 4]
	const float BurnTickDamage = 15.0f;			// 틱당 데미지 (30.0f DPS)[cite: 4]

	float ElectrifiedRemainingTime = 0.0f;
	float ShockImmunityRemainingTime = 0.0f;
	const float MaxElectrifiedDuration = 2.0f;	// 감전 경직 시간[cite: 5]
	const float ShockImmunityWindow = 1.5f;		// 재감전 면역 시간[cite: 5]

	// --- 내부 처리 함수 ---
	void ApplyBurnStatus();
	void ApplyElectricStatus();
	void UpdateStatusEffects(float DeltaTime);
	void EnterCrawlingState();
	void UpdateMovementSpeed();
	void HandleDeath(const FCombatDamageInfo& LastDamageInfo);

	// --- 네트워크 복제 콜백 (클라이언트 시각/물리 동기화) ---
	UFUNCTION()
	void OnRep_CurrentHP();

	UFUNCTION()
	void OnRep_IsCrawling();

	UFUNCTION()
	void OnRep_IsBurning();

	UFUNCTION()
	void OnRep_IsElectrified();
};