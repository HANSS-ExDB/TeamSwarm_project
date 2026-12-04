// 성능/네트워크 스트레스 테스트 전용 더미 좀비.
// AI 컨트롤러 없이 가장 가까운 플레이어(또는 TargetActor)를 향해 직진만 한다.
// 실제 좀비는 Monster AI 파트에서 만들고, 여기 쓰인 풀링/최적화 방식만 가져가면 된다.

#pragma once

#include "CoreMinimal.h"
#include "Core/HBCharacterBase.h"
#include "Horde/HBPoolable.h"
#include "HBStressTestZombie.generated.h"

class UHBHordeOptimizationComponent;

UCLASS()
class TEAMSWARM_PROJECT_API AHBStressTestZombie : public AHBCharacterBase, public IHBPoolable
{
	GENERATED_BODY()

public:
	AHBStressTestZombie();

	virtual void Tick(float DeltaSeconds) override;
	virtual void ApplyHordeDamage_Implementation(const FHordeDamageInfo& DamageInfo) override;

	virtual void OnAcquiredFromPool_Implementation() override;
	virtual void OnReturnedToPool_Implementation() override;

	/** 지정하면 플레이어 대신 이 액터(예: 방어 목표물)를 향해 이동 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StressTest")
	TObjectPtr<AActor> TargetActor;

	/** 목표 재탐색 간격(초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StressTest", meta = (ClampMin = "0.1"))
	float RetargetInterval = 1.0f;

	/** 목표에 이 거리까지 다가가면 멈춤 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StressTest", meta = (ClampMin = "0"))
	float StopDistance = 150.0f;

	/** 메시가 없을 때 캡슐을 게임에서 보이게 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StressTest")
	bool bShowCapsuleInGame = true;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "StressTest")
	void Die();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "StressTest")
	TObjectPtr<UHBHordeOptimizationComponent> Optimization;

private:
	void UpdateTarget();

	TWeakObjectPtr<AActor> CurrentTarget;
	float RetargetTimer = 0.0f;
};
