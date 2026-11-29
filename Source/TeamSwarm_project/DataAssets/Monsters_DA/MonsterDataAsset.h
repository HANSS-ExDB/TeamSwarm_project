#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MonsterDataAsset.generated.h"

class AMonsterCharacter;

/**
 * 병종별 기본 스탯 및 부위 절단 임계치를 정의하는 데이터 에셋 (DA_Monster_Normal 등)
 */
UCLASS(BlueprintType)
class TEAMSWARM_PROJECT_API UMonsterDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// 몬스터 개체 최대 체력
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
	float MaxHP = 100.0f;

	// 기본 추격 이동 속도 (cm/s)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
	float MoveSpeed = 520.0f;

	// 근접 1회 타격 데미지
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
	float AttackDamage = 10.0f;

	// 다리(calf, thigh 본) 누적 피해 도달 시 크롤러 전환 임계치
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Limb")
	float LimbSeverThreshold = 40.0f;

	// 크롤러(Crawling) 상태 전환 시 이동 속도 배율 (기본 520.0f * 0.4f = 208.0f cm/s)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Limb")
	float CrawlerSpeedRatio = 0.4f;

	// 25m 이내 진입 시 스폰/활성화할 몬스터 블루프린트 클래스
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawn")
	TSubclassOf<AMonsterCharacter> MonsterActorClass;
};