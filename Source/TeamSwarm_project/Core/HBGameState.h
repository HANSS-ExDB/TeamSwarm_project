// 모든 클라이언트가 공유하는 매치 데이터. 값 변경은 서버에서 Set 함수로만 하고, 화면 갱신은 이벤트를 구독한다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Types/HBMatchTypes.h"
#include "HBGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWaveChangedSignature, int32, NewWave);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnObjectiveHealthChangedSignature, float, CurrentHP, float, MaxHP);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMatchStateChangedSignature, EHBMatchState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRemainingEnemiesChangedSignature, int32, Remaining);

UCLASS()
class TEAMSWARM_PROJECT_API AHBGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AHBGameState();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ---- 값 (읽기 전용으로 공개. 변경은 아래 Set 함수로) ----

	UPROPERTY(ReplicatedUsing = OnRep_MatchState, BlueprintReadOnly, Category = "Match")
	EHBMatchState MatchState = EHBMatchState::WaitingToStart;

	UPROPERTY(ReplicatedUsing = OnRep_CurrentWave, BlueprintReadOnly, Category = "Horde")
	int32 CurrentWave = 0;

	UPROPERTY(ReplicatedUsing = OnRep_RemainingEnemies, BlueprintReadOnly, Category = "Horde")
	int32 RemainingEnemies = 0;

	UPROPERTY(ReplicatedUsing = OnRep_ObjectiveHealth, BlueprintReadOnly, Category = "Objective")
	float ObjectiveHealth = 1000.0f;

	UPROPERTY(ReplicatedUsing = OnRep_ObjectiveHealth, BlueprintReadOnly, Category = "Objective")
	float MaxObjectiveHealth = 1000.0f;

	// ---- 이벤트 (서버와 클라이언트 모두에서 발생) ----

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnMatchStateChangedSignature OnMatchStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnWaveChangedSignature OnWaveChanged;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnRemainingEnemiesChangedSignature OnRemainingEnemiesChanged;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnObjectiveHealthChangedSignature OnObjectiveHealthChanged;

	// ---- 서버 전용 변경 함수 ----

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Match")
	void SetMatchState(EHBMatchState NewState);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Horde")
	void SetCurrentWave(int32 NewWave);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Horde")
	void SetRemainingEnemies(int32 NewRemaining);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Objective")
	void SetObjectiveHealth(float NewHealth, float NewMaxHealth);

	UFUNCTION(BlueprintPure, Category = "Match")
	bool IsMatchInProgress() const { return MatchState == EHBMatchState::InProgress; }

protected:
	UFUNCTION()
	void OnRep_MatchState();

	UFUNCTION()
	void OnRep_CurrentWave();

	UFUNCTION()
	void OnRep_RemainingEnemies();

	UFUNCTION()
	void OnRep_ObjectiveHealth();
};
