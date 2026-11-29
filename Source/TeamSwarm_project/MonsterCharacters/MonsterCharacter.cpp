#include "TeamSwarm_project/MonsterCharacters/MonsterCharacter.h"
#include "TeamSwarm_project/DataAssets/Monsters_DA/MonsterDataAsset.h"
#include "Net/UnrealNetwork.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayTagsManager.h"

AMonsterCharacter::AMonsterCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	// 기본 콜리전 및 이동 설정
	GetCapsuleComponent()->InitCapsuleSize(34.0f, 88.0f);
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
}

void AMonsterCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 서버 권한으로 연산된 핵심 상태를 클라이언트에 동기화[cite: 11]
	DOREPLIFETIME(AMonsterCharacter, CurrentHP);
	DOREPLIFETIME(AMonsterCharacter, bIsCrawling);
	DOREPLIFETIME(AMonsterCharacter, bIsBurning);
	DOREPLIFETIME(AMonsterCharacter, bIsElectrified);
	DOREPLIFETIME(AMonsterCharacter, ActiveStateTags);
}

void AMonsterCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority() && MonsterDataAsset)
	{
		CurrentHP = MonsterDataAsset->MaxHP;
		UpdateMovementSpeed();
	}
}

void AMonsterCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 상태이상 타이머 및 도트 데미지는 서버에서만 연산[cite: 11]
	if (HasAuthority())
	{
		UpdateStatusEffects(DeltaTime);
	}
}

void AMonsterCharacter::ApplyCombatDamage_Implementation(const FCombatDamageInfo& DamageInfo)
{
	// 모든 실제 데미지 및 상태 전환 판정은 서버 단독 처리[cite: 11]
	if (!HasAuthority() || CurrentHP <= 0.0f)
	{
		return;
	}

	// 1. 속성별 상태이상 처리
	if (DamageInfo.DamageType == ECombatDamageType::Fire)
	{
		ApplyBurnStatus();
	}
	else if (DamageInfo.DamageType == ECombatDamageType::Electric)
	{
		ApplyElectricStatus();
	}

	// 2. 체력 차감
	CurrentHP = FMath::Max(0.0f, CurrentHP - DamageInfo.DamageAmount);

	// 3. 다리(calf, thigh) 부위 누적 피해 및 크롤러 전환 판정[cite: 2, 23]
	if (!bIsCrawling && DamageInfo.HitZone == EHitZone::Limb && MonsterDataAsset)
	{
		const FString BoneStr = DamageInfo.HitBoneName.ToString().ToLower();
		if (BoneStr.Contains(TEXT("calf")) || BoneStr.Contains(TEXT("thigh")) || DamageInfo.HitBoneName == NAME_None)
		{
			AccumulatedLegDamage += DamageInfo.DamageAmount;
			if (AccumulatedLegDamage >= MonsterDataAsset->LimbSeverThreshold)
			{
				EnterCrawlingState();
			}
		}
	}

	// 4. 사망 판정
	if (CurrentHP <= 0.0f)
	{
		HandleDeath(DamageInfo);
	}
}

void AMonsterCharacter::InitializeFromSwarmData(const FMonsterSwarmData& SwarmData)
{
	if (!HasAuthority())
	{
		return;
	}

	if (SwarmData.MonsterData)
	{
		MonsterDataAsset = SwarmData.MonsterData;
	}

	SetActorLocationAndRotation(SwarmData.Location, SwarmData.Rotation);
	CurrentHP = SwarmData.CurrentHP;
	AccumulatedLegDamage = SwarmData.AccumulatedLegDamage;

	// 원거리에서 이미 다리가 절단된 상태라면 크롤러로 즉시 전환
	if (SwarmData.bIsCrawling && !bIsCrawling)
	{
		EnterCrawlingState();
	}

	// 원거리 화염 장판에 닿아 불타고 있던 상태 인계[cite: 5]
	if (SwarmData.BurnRemainingTime > 0.0f)
	{
		BurnRemainingTime = SwarmData.BurnRemainingTime;
		bIsBurning = true;
		OnRep_IsBurning();
	}

	if (SwarmData.ElectrifiedRemainingTime > 0.0f)
	{
		ElectrifiedRemainingTime = SwarmData.ElectrifiedRemainingTime;
		bIsElectrified = true;
		OnRep_IsElectrified();
	}

	UpdateMovementSpeed();
}

void AMonsterCharacter::ResetMonsterState()
{
	if (!HasAuthority())
	{
		return;
	}

	CurrentHP = MonsterDataAsset ? MonsterDataAsset->MaxHP : 100.0f;
	AccumulatedLegDamage = 0.0f;

	bIsCrawling = false;
	bIsBurning = false;
	bIsElectrified = false;

	BurnRemainingTime = 0.0f;
	BurnTickTimer = 0.0f;
	ElectrifiedRemainingTime = 0.0f;
	ShockImmunityRemainingTime = 0.0f;

	ActiveStateTags.Reset();

	// 캡슐 크기 및 콜리전 원상 복구
	GetCapsuleComponent()->InitCapsuleSize(34.0f, 88.0f);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	UpdateMovementSpeed();
}

void AMonsterCharacter::ApplyBurnStatus()
{
	// 중첩 없이 지속 시간만 4.0f초로 초기화[cite: 4, 5]
	BurnRemainingTime = MaxBurnDuration;
	if (!bIsBurning)
	{
		bIsBurning = true;
		ActiveStateTags.AddTag(FGameplayTag::RequestGameplayTag(FName("State.Status.Burning")));
		OnRep_IsBurning();
	}
}

void AMonsterCharacter::ApplyElectricStatus()
{
	// 재감전 면역 시간(1.5f초) 중에는 경직 무시[cite: 5]
	if (ShockImmunityRemainingTime > 0.0f)
	{
		return;
	}

	ElectrifiedRemainingTime = MaxElectrifiedDuration;
	if (!bIsElectrified)
	{
		bIsElectrified = true;
		ActiveStateTags.AddTag(FGameplayTag::RequestGameplayTag(FName("State.Status.Electrified")));
		OnRep_IsElectrified();
		UpdateMovementSpeed();
	}

	// TODO: 특수 몬스터의 경우 진행 중인 돌진/제압 몽타주 강제 취소(Interrupt) 처리[cite: 6]
	StopAnimMontage();
}

void AMonsterCharacter::UpdateStatusEffects(float DeltaTime)
{
	// 1. 화상 지속 피해 연산 (0.5f초마다 15.0f 데미지)[cite: 4]
	if (bIsBurning)
	{
		BurnRemainingTime -= DeltaTime;
		BurnTickTimer += DeltaTime;

		if (BurnTickTimer >= BurnTickInterval)
		{
			BurnTickTimer -= BurnTickInterval;
			CurrentHP = FMath::Max(0.0f, CurrentHP - BurnTickDamage);

			if (CurrentHP <= 0.0f)
			{
				FCombatDamageInfo BurnKillInfo;
				BurnKillInfo.DamageType = ECombatDamageType::Fire;
				HandleDeath(BurnKillInfo);
				return;
			}
		}

		if (BurnRemainingTime <= 0.0f)
		{
			bIsBurning = false;
			BurnTickTimer = 0.0f;
			ActiveStateTags.RemoveTag(FGameplayTag::RequestGameplayTag(FName("State.Status.Burning")));
			OnRep_IsBurning();
		}
	}

	// 2. 감전 경직 및 면역 타이머 연산[cite: 5]
	if (bIsElectrified)
	{
		ElectrifiedRemainingTime -= DeltaTime;
		if (ElectrifiedRemainingTime <= 0.0f)
		{
			bIsElectrified = false;
			ShockImmunityRemainingTime = ShockImmunityWindow; // 해제 직후 1.5f초 면역 부여[cite: 5]
			ActiveStateTags.RemoveTag(FGameplayTag::RequestGameplayTag(FName("State.Status.Electrified")));
			OnRep_IsElectrified();
			UpdateMovementSpeed();
		}
	}
	else if (ShockImmunityRemainingTime > 0.0f)
	{
		ShockImmunityRemainingTime = FMath::Max(0.0f, ShockImmunityRemainingTime - DeltaTime);
	}
}

void AMonsterCharacter::EnterCrawlingState()
{
	bIsCrawling = true;
	ActiveStateTags.AddTag(FGameplayTag::RequestGameplayTag(FName("State.Monster.Crawling")));
	OnRep_IsCrawling();
	UpdateMovementSpeed();
}

void AMonsterCharacter::UpdateMovementSpeed()
{
	if (!GetCharacterMovement() || !MonsterDataAsset)
	{
		return;
	}

	// 감전 상태일 때는 이동 완전 봉쇄[cite: 5]
	if (bIsElectrified)
	{
		GetCharacterMovement()->MaxWalkSpeed = 0.0f;
		return;
	}

	// 크롤러 상태일 때는 0.4f 배율(208.0f cm/s) 적용[cite: 2, 23]
	const float BaseSpeed = MonsterDataAsset->MoveSpeed;
	GetCharacterMovement()->MaxWalkSpeed = bIsCrawling ? (BaseSpeed * MonsterDataAsset->CrawlerSpeedRatio) : BaseSpeed;
}

void AMonsterCharacter::HandleDeath(const FCombatDamageInfo& LastDamageInfo)
{
	// TODO: 사망 몽타주/래그돌 전환, 콜리전 비활성화 후 오브젝트 풀 반환 타이머 연결[cite: 6, 32]
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->DisableMovement();
}

void AMonsterCharacter::OnRep_CurrentHP()
{
	// 클라이언트 측 피격 UI나 히트마커 피드백이 필요할 경우 여기서 처리
}

void AMonsterCharacter::OnRep_IsCrawling()
{
	if (bIsCrawling)
	{
		// 크롤러 전환 시 캡슐 높이를 낮춰 낮은 엄폐물 통과 및 피격 판정 동기화
		GetCapsuleComponent()->SetCapsuleSize(34.0f, 40.0f);
		UpdateMovementSpeed();
	}
}

void AMonsterCharacter::OnRep_IsBurning()
{
	// 최적화 규칙: 나이아가라 파티클 대신 캐릭터 머티리얼의 Emissive 파라미터만 제어[cite: 5]
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetScalarParameterValueOnMaterials(TEXT("BurnEmissiveIntensity"), bIsBurning ? 1.0f : 0.0f);
	}
}

void AMonsterCharacter::OnRep_IsElectrified()
{
	UpdateMovementSpeed();
	// TODO: 감전 경직 루프 애니메이션 또는 스파크 머티리얼 파라미터 제어[cite: 5]
}