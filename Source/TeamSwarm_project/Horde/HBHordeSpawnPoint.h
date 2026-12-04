// 레벨에 배치하는 좀비 스폰 포인트. 진입로(Lane) 단위로 LaneTag 를 맞춰 묶는다.
// 지면에서 약간 띄워(캡슐 반높이 정도) 배치할 것.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HBHordeSpawnPoint.generated.h"

UCLASS()
class TEAMSWARM_PROJECT_API AHBHordeSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	AHBHordeSpawnPoint();

	/** 같은 진입로의 스폰 포인트끼리 같은 태그 (예: Lane_North) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Horde")
	FName LaneTag;

	/** 이 반경 안에서 랜덤 위치에 스폰 (겹침 방지) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Horde", meta = (ClampMin = "0"))
	float SpawnRadius = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Horde")
	bool bEnabled = true;

	UFUNCTION(BlueprintPure, Category = "Horde")
	FTransform GetRandomSpawnTransform() const;

#if WITH_EDITORONLY_DATA
private:
	UPROPERTY(VisibleAnywhere, Category = "Horde")
	TObjectPtr<class UArrowComponent> Arrow;
#endif
};
