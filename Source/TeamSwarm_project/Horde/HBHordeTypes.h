// Horde/Optimization 파트 공용 타입: 웨이브 데이터 테이블 행, 웨이브 상태.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HBHordeTypes.generated.h"

UENUM(BlueprintType)
enum class EHBWaveState : uint8
{
	Idle		UMETA(DisplayName = "Idle"),		// 매치 시작 전
	Prep		UMETA(DisplayName = "Prep"),		// 웨이브 전 준비/정비 시간
	Combat		UMETA(DisplayName = "Combat"),		// 스폰 + 전투 중
	Cleared		UMETA(DisplayName = "Cleared"),		// 웨이브 클리어 직후 (짧은 연출 구간)
	Completed	UMETA(DisplayName = "Completed")	// 모든 웨이브 클리어
};

/** 한 웨이브 안에서 "어떤 적을 몇 마리, 어느 진입로로" 스폰할지 */
USTRUCT(BlueprintType)
struct FHBWaveSpawnEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave")
	TSubclassOf<AActor> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave", meta = (ClampMin = "0"))
	int32 Count = 10;

	/** 비워두면 모든 스폰 포인트 중 랜덤. 값이 있으면 같은 LaneTag 를 가진 스폰 포인트만 사용 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave")
	FName LaneTag;
};

/** DT_WaveData 의 행 구조체. 행 순서 = 웨이브 순서 */
USTRUCT(BlueprintType)
struct FHBWaveRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave")
	TArray<FHBWaveSpawnEntry> Spawns;

	/** 이 웨이브 시작 전 준비 시간(초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave", meta = (ClampMin = "0"))
	float PrepDuration = 30.0f;

	/** 스폰 배치 간격(초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave", meta = (ClampMin = "0.01"))
	float SpawnInterval = 0.5f;

	/** 한 번의 배치에서 스폰할 최대 수 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave", meta = (ClampMin = "1"))
	int32 SpawnBatchSize = 5;
};
