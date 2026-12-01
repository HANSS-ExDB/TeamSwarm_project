#include "MonsterCharacter.h"
#include "DataAssets/MonsterDataAsset.h"
#include "Net/UnrealNetwork.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AMonsterCharacter::AMonsterCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	GetCapsuleComponent()->InitCapsuleSize(34.0f, 88.0f);
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
}

void AMonsterCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// MaxHealth, CurrentHealth는 부모(AHBCharacterBase)에서 이미 복제 등록됨[cite: 38]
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
		MaxHealth = MonsterDataAsset->MaxHP;
		CurrentHealth = MaxHealth;
		UpdateMovementSpeed();
	}
}

void AMonsterCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (HasAuthority())
	{
		UpdateStatusEffects(DeltaTime);
	}
}

void AMonsterCharacter::ApplyHordeDamage_Implementation(const FHordeDamageInfo& DamageInfo)
{
	if (!HasAuthority() || CurrentHealth <= 0.0f)
	{
		return;
	}

	// 1. 부모 클래스(AHBCharacterBase)의 기본 체력 차감 로직 실행[cite: 38]
	Super::ApplyHordeDamage_Implementation(DamageInfo);

	// 2. 코어 상태이상 분기 처리 (EStatusEffectType: None, Push, Burn, Electric)
	switch (DamageInfo.StatusEffect)
	{
	case EStatusEffectType::Push:
		ApplyPushKnockback(DamageInfo.DamageCauser);
		break;

	case EStatusEffectType::Burn:
		ApplyBurnStatus();
		break;

	case EStatusEffectType::Electric:
		ApplyElectricStatus();
		break;

	default:
		break;
	}

	// 3. 사지(Limb) 누적 피해 및 크롤러 전환 판정[cite: 34]
	if (!bIsCrawling && DamageInfo.HitZone == EHitZone::Limb && MonsterDataAsset)
	{
		AccumulatedLimbDamage += DamageInfo.BaseDamage;
		if (AccumulatedLimbDamage >= MonsterDataAsset->LimbSeverThreshold)
		{
			EnterCrawlingState();
		}
	}

	// 4. 사망 판정
	if (CurrentHealth <= 0.0f)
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
		MaxHealth = MonsterDataAsset->MaxHP;
	}

	SetActorLocationAndRotation(SwarmData.Location, SwarmData.Rotation);
	CurrentHealth = SwarmData.CurrentHP;
	AccumulatedLimbDamage = SwarmData.AccumulatedLimbDamage;

	if (SwarmData.bIsCrawling && !bIsCrawling)
	{
		EnterCrawlingState();
	}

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

	MaxHealth = MonsterDataAsset ? MonsterDataAsset->MaxHP : 100.0f;
	CurrentHealth = MaxHealth;
	AccumulatedLimbDamage = 0.0f;

	bIsCrawling = false;
	bIsBurning = false;
	bIsElectrified = false;

	BurnRemainingTime = 0.0f;
	BurnTickTimer = 0.0f;
	ElectrifiedRemainingTime = 0.0f;
	ShockImmunityRemainingTime = 0.0f;

	ActiveStateTags.Reset();

	GetCapsuleComponent()->InitCapsuleSize(34.0f, 88.0f);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	UpdateMovementSpeed();
}

void AMonsterCharacter::ApplyPushKnockback(AActor* DamageCauser)
{
	if (!DamageCauser)
	{
		return;
	}

	FVector PushDir = (GetActorLocation() - DamageCauser->GetActorLocation()).GetSafeNormal2D();
	if (!PushDir.IsNearlyZero())
	{
		LaunchCharacter(PushDir * PushKnockbackStrength + FVector(0.0f, 0.0f, 150.0f), true, false);
	}
}

void AMonsterCharacter::ApplyBurnStatus()
{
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

	StopAnimMontage();
}

void AMonsterCharacter::UpdateStatusEffects(float DeltaTime)
{
	if (bIsBurning)
	{
		BurnRemainingTime -= DeltaTime;
		BurnTickTimer += DeltaTime;

		if (BurnTickTimer >= BurnTickInterval)
		{
			BurnTickTimer -= BurnTickInterval;
			CurrentHealth = FMath::Max(0.0f, CurrentHealth - BurnTickDamage);

			if (CurrentHealth <= 0.0f)
			{
				FHordeDamageInfo BurnKillInfo;
				BurnKillInfo.StatusEffect = EStatusEffectType::Burn;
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

	if (bIsElectrified)
	{
		ElectrifiedRemainingTime -= DeltaTime;
		if (ElectrifiedRemainingTime <= 0.0f)
		{
			bIsElectrified = false;
			ShockImmunityRemainingTime = ShockImmunityWindow;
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

	if (bIsElectrified)
	{
		GetCharacterMovement()->MaxWalkSpeed = 0.0f;
		return;
	}

	const float BaseSpeed = MonsterDataAsset->MoveSpeed;
	GetCharacterMovement()->MaxWalkSpeed = bIsCrawling ? (BaseSpeed * MonsterDataAsset->CrawlerSpeedRatio) : BaseSpeed;
}

void AMonsterCharacter::HandleDeath(const FHordeDamageInfo& LastDamageInfo)
{
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->DisableMovement();
	// TODO: 사망 몽타주/래그돌 전환 및 오브젝트 풀 반환 처리
}

void AMonsterCharacter::OnRep_IsCrawling()
{
	if (bIsCrawling)
	{
		GetCapsuleComponent()->SetCapsuleSize(34.0f, 40.0f);
		UpdateMovementSpeed();
	}
}

void AMonsterCharacter::OnRep_IsBurning()
{
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetScalarParameterValueOnMaterials(TEXT("BurnEmissiveIntensity"), bIsBurning ? 1.0f : 0.0f);
	}
}

void AMonsterCharacter::OnRep_IsElectrified()
{
	UpdateMovementSpeed();
}