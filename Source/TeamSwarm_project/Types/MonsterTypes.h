#pragma once

#include "CoreMinimal.h"
#include "MonsterTypes.generated.h"

class UMonsterDataAsset;

/**
 * [Part 5 Horde 연동용 규격]
 * 25m 밖 원거리 군집 시뮬레이션 데이터가 25m 안으로 진입할 때
 * AMonsterCharacter::InitializeFromSwarmData()로 넘겨줄 데이터 묶음입니다.
 */
USTRUCT(BlueprintType)
struct TEAMSWARM_PROJECT_API FMonsterSwarmData
{
	GENERATED_BODY()

	// 병종 스탯 에셋 참조
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swarm")
	TObjectPtr<UMonsterDataAsset> MonsterData = nullptr;

	// 현재 월드 위치 및 회전값
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swarm|Transform")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swarm|Transform")
	FRotator Rotation = FRotator::ZeroRotator;

	// 원거리 화염 장판 등으로 깎인 현재 잔여 체력
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swarm|Combat")
	float CurrentHP = 100.0f;

	// 다리 부위(Limb) 누적 피해량 및 크롤러 여부
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swarm|Combat")
	float AccumulatedLimbDamage = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swarm|Combat")
	bool bIsCrawling = false;

	// 원거리 화염 장판 피격 후 남은 화상 지속시간 (0보다 크면 불타는 상태로 스폰)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swarm|Status")
	float BurnRemainingTime = 0.0f;

	// 남은 감전 경직 시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swarm|Status")
	float ElectrifiedRemainingTime = 0.0f;
};