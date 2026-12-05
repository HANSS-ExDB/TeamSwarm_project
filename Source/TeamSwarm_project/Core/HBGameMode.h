// 서버 전용 매치 규칙: 접속 인원, 매치 시작/종료, 다운·소생·사망, 승패 판정.
// GameMode 는 서버에만 존재하므로 여기 함수들은 서버에서만 호출된다.
// 수치는 BP_HBGameMode 의 Class Defaults 에서 조정한다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Types/HBMatchTypes.h"
#include "Types/HordeTypes.h"
#include "HBGameMode.generated.h"

class AHBGameState;
class AHBPlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHBMatchEndedSignature, bool, bVictory);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHBMatchStartedSignature);

UCLASS()
class TEAMSWARM_PROJECT_API AHBGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AHBGameMode();

	// ---- 규칙 수치 ----

	/** 최대 접속 인원 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rules|Match", meta = (ClampMin = "1"))
	int32 MaxPlayers = 4;

	/** 이 인원이 모이면 자동 시작 (bAutoStartMatch 일 때) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rules|Match", meta = (ClampMin = "1"))
	int32 MinPlayersToStart = 1;

	/** false 면 StartMatch() 를 직접 호출해야 시작 (로비가 생기면 끔) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rules|Match")
	bool bAutoStartMatch = true;

	/** 시작 조건을 만족한 뒤 실제 시작까지 대기(초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rules|Match", meta = (ClampMin = "0"))
	float StartMatchDelay = 3.0f;

	/** 다운 후 소생받지 못하면 사망하기까지 시간(초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rules|Downed", meta = (ClampMin = "1"))
	float BleedOutDuration = 30.0f;

	/** 소생 시 회복되는 체력 비율 (최대 체력 기준) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rules|Downed", meta = (ClampMin = "0.01", ClampMax = "1"))
	float ReviveHealthRatio = 0.3f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rules|Objective", meta = (ClampMin = "1"))
	float ObjectiveMaxHealth = 1000.0f;

	// ---- 서버 이벤트 (Horde 등 서버 시스템이 구독) ----

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnHBMatchStartedSignature OnMatchStarted;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnHBMatchEndedSignature OnMatchEnded;

	// ---- 매치 흐름 ----

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Match")
	void StartMatch();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Match")
	void EndMatch(bool bVictory);

	/** 마지막 웨이브를 막았을 때 Horde 쪽에서 호출 → 승리 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Match")
	void NotifyAllWavesCompleted();

	UFUNCTION(BlueprintPure, Category = "Match")
	EHBMatchState GetMatchState() const;

	// ---- 웨이브 / 목표물 ----

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Horde")
	void StartWave(int32 WaveNumber);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Objective")
	void DamageObjective(float DamageAmount);

	// ---- 다운 / 소생 / 사망 ----

	/** 플레이어 캐릭터 체력이 0 이 됐을 때 (AHBCharacterBase 가 호출) */
	void HandlePlayerHealthDepleted(AController* Victim, const FHordeDamageInfo& DamageInfo);

	/** 다운된 플레이어를 소생. 상호작용 쪽(Part 6)에서 호출. 성공하면 true */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Player")
	bool RevivePlayer(AController* Target, AController* Reviver = nullptr);

	/** 사망한 플레이어를 다시 스폰 (리스폰 규칙은 미정. 웨이브 시작 시 호출 등) */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Player")
	void RespawnDeadPlayers();

	UFUNCTION(BlueprintImplementableEvent, Category = "Network")
	void SpawnAllyBotForEmptySlot();

protected:
	virtual void InitGameState() override;
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

	UFUNCTION(BlueprintNativeEvent, Category = "Objective")
	void OnObjectiveDestroyed();

	AHBGameState* GetHBGameState() const;

	void TryScheduleMatchStart();
	void SetPlayerDowned(AController* Victim);
	void HandleBleedOut(TWeakObjectPtr<AController> Victim);
	void ClearBleedOutTimer(AController* Victim);
	void CheckDefeatCondition(const AController* IgnoredController = nullptr);

	FTimerHandle StartMatchTimer;
	TMap<TWeakObjectPtr<AController>, FTimerHandle> BleedOutTimers;
};
