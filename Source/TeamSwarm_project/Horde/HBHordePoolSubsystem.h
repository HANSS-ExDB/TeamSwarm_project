// 좀비 등 대량 스폰 액터용 오브젝트 풀 (서버 전용).
// Spawn/Destroy 대신 Acquire/Release 로 재사용해 GC·스폰 비용을 줄인다.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HBHordePoolSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHBOnPooledActorReleased, AActor*, Actor);

USTRUCT()
struct FHBPoolBucket
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<TObjectPtr<AActor>> Inactive;
};

UCLASS()
class TEAMSWARM_PROJECT_API UHBHordePoolSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/** 풀에서 하나 꺼내 Transform 위치에 활성화한다. 풀이 비었으면 새로 스폰. 서버에서만 동작 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Horde|Pool", meta = (DeterminesOutputType = "ActorClass"))
	AActor* AcquireActor(TSubclassOf<AActor> ActorClass, const FTransform& Transform);

	/** 사망 등으로 더 이상 쓰지 않는 액터를 풀에 반납. Destroy 대신 이걸 호출해야 한다 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Horde|Pool")
	void ReleaseActor(AActor* Actor);

	/** 웨이브 시작 전 미리 Count 만큼 만들어 둔다 (첫 스폰 렉 방지) */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Horde|Pool")
	void Prewarm(TSubclassOf<AActor> ActorClass, int32 Count);

	/** 현재 활성(월드에 나와 있는) 풀 액터 전부 반납 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Horde|Pool")
	void ReleaseAll();

	UFUNCTION(BlueprintPure, Category = "Horde|Pool")
	int32 GetActiveCount() const { return ActiveActors.Num(); }

	UFUNCTION(BlueprintPure, Category = "Horde|Pool")
	int32 GetInactiveCount() const;

	UFUNCTION(BlueprintPure, Category = "Horde|Pool")
	bool IsActorActive(const AActor* Actor) const { return ActiveActors.Contains(Actor); }

	/** 액터가 풀에 반납될 때마다 (웨이브 매니저가 남은 적 수 계산에 사용) */
	UPROPERTY(BlueprintAssignable, Category = "Horde|Pool")
	FHBOnPooledActorReleased OnActorReleased;

	/** 비활성 액터를 숨겨둘 위치 */
	static const FVector HiddenLocation;

private:
	AActor* SpawnNew(UClass* ActorClass, const FTransform& Transform);
	void Activate(AActor* Actor, const FTransform& Transform);
	void Deactivate(AActor* Actor);

	UFUNCTION()
	void HandlePooledActorDestroyed(AActor* DestroyedActor);

	UPROPERTY()
	TMap<TObjectPtr<UClass>, FHBPoolBucket> Buckets;

	UPROPERTY()
	TSet<TObjectPtr<AActor>> ActiveActors;
};
