// 웨이브 진행 매니저. 레벨에 하나 배치한다.
// 서버: DT_WaveData 를 읽어 Prep -> Combat -> Cleared -> (다음 웨이브 Prep | Completed) 순으로 진행하고,
//       스폰 포인트 + 오브젝트 풀로 적을 스폰한다. 동시 존재 수가 MaxConcurrentEnemies 를 넘으면 대기열에서 기다린다.
// 클라: WaveState / PhaseEndServerTime 을 복제받아 UI 에서 쓴다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Horde/HBHordeTypes.h"
#include "HBWaveManager.generated.h"

class AHBHordeSpawnPoint;
class UDataTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHBOnWaveStateChanged, EHBWaveState, NewState, int32, WaveNumber);

USTRUCT()
struct FHBPendingSpawn
{
	GENERATED_BODY()

	UPROPERTY()
	TSubclassOf<AActor> EnemyClass;

	UPROPERTY()
	FName LaneTag;
};

UCLASS()
class TEAMSWARM_PROJECT_API AHBWaveManager : public AActor
{
	GENERATED_BODY()

public:
	AHBWaveManager();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ---------- 설정 ----------

	/** Row Structure = FHBWaveRow. 행 순서대로 웨이브 1, 2, 3 ... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Horde|Config", meta = (RequiredAssetDataTags = "RowStructure=/Script/TeamSwarm_project.HBWaveRow"))
	TObjectPtr<UDataTable> WaveTable;

	/** 월드에 동시에 존재할 수 있는 적 최대 수. 초과분은 대기열에서 순차 스폰 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Horde|Config", meta = (ClampMin = "1"))
	int32 MaxConcurrentEnemies = 150;

	/** BeginPlay 시 자동으로 StartMatch 호출 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Horde|Config")
	bool bAutoStart = true;

	/** 클리어 후 다음 Prep 으로 넘어가기 전 대기 시간 (연출용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Horde|Config", meta = (ClampMin = "0"))
	float ClearedDuration = 3.0f;

	/** 웨이브 시작 시 풀을 미리 채워 둘지 (첫 스폰 렉 방지) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Horde|Config")
	bool bPrewarmPool = true;

	// ---------- 조작 (서버) ----------

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Horde")
	void StartMatch();

	/** WaveNumber 는 1부터. 해당 웨이브의 Prep 부터 시작 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Horde")
	void StartWaveFromPrep(int32 WaveNumber);

	/** 준비 시간을 건너뛰고 바로 전투 시작 (전원 Ready 등) */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Horde")
	void SkipPrep();

	/** 진행 중지 + 활성 적 전부 풀로 반납 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Horde")
	void StopMatch();

	// ---------- 조회 ----------

	UFUNCTION(BlueprintPure, Category = "Horde")
	EHBWaveState GetWaveState() const { return WaveState; }

	UFUNCTION(BlueprintPure, Category = "Horde")
	int32 GetCurrentWaveNumber() const { return CurrentWaveNumber; }

	UFUNCTION(BlueprintPure, Category = "Horde")
	int32 GetTotalWaves() const;

	/** 현재 단계(Prep 등)의 남은 시간. 시간 제한 없는 단계면 -1 */
	UFUNCTION(BlueprintPure, Category = "Horde")
	float GetPhaseTimeRemaining() const;

	UFUNCTION(BlueprintPure, Category = "Horde")
	int32 GetAliveEnemyCount() const { return AliveEnemies.Num(); }

	UFUNCTION(BlueprintPure, Category = "Horde")
	int32 GetQueuedEnemyCount() const { return PendingSpawns.Num(); }

	/** 서버/클라 모두에서 상태가 바뀔 때 호출 */
	UPROPERTY(BlueprintAssignable, Category = "Horde")
	FHBOnWaveStateChanged OnWaveStateChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void SetState(EHBWaveState NewState, float Duration);
	void EnterCombat();
	void SpawnBatch();
	void CheckWaveCleared();
	void OnClearedFinished();
	void UpdateGameState();
	void GatherSpawnPoints();
	AHBHordeSpawnPoint* PickSpawnPoint(FName LaneTag) const;
	const FHBWaveRow* GetWaveRow(int32 WaveNumber) const;
	class UHBHordePoolSubsystem* GetPool() const;

	UFUNCTION()
	void HandleEnemyReleased(AActor* Actor);

	UFUNCTION()
	void OnRep_WaveState();

	UPROPERTY(ReplicatedUsing = OnRep_WaveState)
	EHBWaveState WaveState = EHBWaveState::Idle;

	UPROPERTY(Replicated)
	int32 CurrentWaveNumber = 0;

	/** 현재 단계가 끝나는 서버 시간 (GameState 서버 시간 기준). 0 이하면 시간 제한 없음 */
	UPROPERTY(Replicated)
	float PhaseEndServerTime = 0.0f;

	UPROPERTY()
	TArray<FHBPendingSpawn> PendingSpawns;

	UPROPERTY()
	TSet<TObjectPtr<AActor>> AliveEnemies;

	UPROPERTY()
	TArray<TObjectPtr<AHBHordeSpawnPoint>> SpawnPoints;

	FTimerHandle PhaseTimer;
	FTimerHandle SpawnTimer;
};
