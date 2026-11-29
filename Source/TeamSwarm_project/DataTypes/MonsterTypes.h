#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MonsterTypes.generated.h"

class UMonsterDataAsset;

/**
 * 공격 속성 분류 (Part 3 전투 파트 공통 사용)
 */
UENUM(BlueprintType)
enum class ECombatDamageType : uint8
{
	Ballistic	UMETA(DisplayName = "Ballistic"),	// 기본 총탄 (부위 배율 및 관통 적용)
	Explosive	UMETA(DisplayName = "Explosive"),	// 폭발물 (래그돌 넉백 및 피라미드 즉시 붕괴)
	Fire		UMETA(DisplayName = "Fire"),		// 화상 (지속 도트 데미지 및 머티리얼 연소 효과)
	Electric	UMETA(DisplayName = "Electric")		// 전기 (2초간 이동·공격 봉쇄 및 특수 패턴 강제 취소)
};

/**
 * 피격 부위 분류 (DT_HitZoneMultiplier 매핑용)
 */
UENUM(BlueprintType)
enum class EHitZone : uint8
{
	Head		UMETA(DisplayName = "Head"),		// 머리 (2.0배)
	Torso		UMETA(DisplayName = "Torso"),		// 몸통 (1.0배)
	Limb		UMETA(DisplayName = "Limb")			// 팔/다리 (0.5배, 다리 누적 40.0f 시 크롤러 전환)
};

/**
 * 피격 시 전달되는 데미지 패킷 구조체 (Part 3 -> Part 4 전달용)
 */
USTRUCT(BlueprintType)
struct TEAMSWARM_PROJECT_API FCombatDamageInfo
{
	GENERATED_BODY()

	// 기본 데미지 (관통 감쇠 및 부위 배율 계산 전 또는 후의 최종 산출치)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	float DamageAmount = 0.0f;

	// 데미지 속성 (총탄, 폭발, 화염, 전기)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	ECombatDamageType DamageType = ECombatDamageType::Ballistic;

	// 피격 부위 (다리 절단 판정용)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	EHitZone HitZone = EHitZone::Torso;

	// 피격된 본 이름 (calf, thigh 등 하체 정밀 판별용)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	FName HitBoneName = NAME_None;

	// 피격 방향 및 충격량 (래그돌/넉백 연출용)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	FVector HitDirection = FVector::ZeroVector;

	// 가해자 액터 (어그로 및 아군 오사 판별용)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	TObjectPtr<AActor> DamageCauser = nullptr;
};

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

	// 원거리 장판 등으로 깎인 현재 잔여 체력
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swarm|Combat")
	float CurrentHP = 100.0f;

	// 다리 누적 피해량 및 크롤러 여부
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swarm|Combat")
	float AccumulatedLegDamage = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swarm|Combat")
	bool bIsCrawling = false;

	// 원거리 화염 장판 피격 후 남은 화상 지속시간 (0보다 크면 불타는 상태로 스폰)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swarm|Status")
	float BurnRemainingTime = 0.0f;

	// 남은 감전 경직 시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Swarm|Status")
	float ElectrifiedRemainingTime = 0.0f;
};