// 플레이어별 공개 데이터(생존 상태, 킬 수 등). 폰이 죽거나 바뀌어도 유지된다.
// 값 변경은 서버에서만(AHBGameMode 가 호출). 화면 갱신은 이벤트를 구독한다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Types/HBMatchTypes.h"
#include "HBPlayerState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLifeStateChangedSignature, class AHBPlayerState*, PlayerState, EHBPlayerLifeState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKillCountChangedSignature, int32, NewKillCount);

UCLASS()
class TEAMSWARM_PROJECT_API AHBPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ---- 값 ----

	UPROPERTY(ReplicatedUsing = OnRep_LifeState, BlueprintReadOnly, Category = "Player")
	EHBPlayerLifeState LifeState = EHBPlayerLifeState::Alive;

	/** 다운 상태에서 사망하는 서버 시각 (GetServerWorldTimeSeconds 기준). 다운이 아니면 0 */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Player")
	float BleedOutEndServerTime = 0.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Player")
	bool bIsAllyBot = false;

	UPROPERTY(ReplicatedUsing = OnRep_KillCount, BlueprintReadOnly, Category = "Stats")
	int32 KillCount = 0;

	// ---- 이벤트 ----

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnLifeStateChangedSignature OnLifeStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnKillCountChangedSignature OnKillCountChanged;

	// ---- 조회 ----

	UFUNCTION(BlueprintPure, Category = "Player")
	bool IsAlive() const { return LifeState == EHBPlayerLifeState::Alive; }

	/** 다운 또는 사망 (행동 불가) */
	UFUNCTION(BlueprintPure, Category = "Player")
	bool IsIncapacitated() const { return LifeState != EHBPlayerLifeState::Alive; }

	/** 다운 상태일 때 남은 사망까지 시간(초). 다운이 아니면 0 */
	UFUNCTION(BlueprintPure, Category = "Player")
	float GetBleedOutTimeRemaining() const;

	// ---- 서버 전용 변경 함수 (규칙 판단은 GameMode 가 하고 여기서는 값만 바꾼다) ----

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Player")
	void SetLifeState(EHBPlayerLifeState NewState, float InBleedOutEndServerTime = 0.0f);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Stats")
	void AddKill(int32 Amount = 1);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Player")
	void SetIsAllyBot(bool bNewIsAllyBot);

protected:
	UFUNCTION()
	void OnRep_LifeState();

	UFUNCTION()
	void OnRep_KillCount();
};
