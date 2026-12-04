#include "Horde/HBStressTestZombie.h"
#include "Horde/HBHordeOptimizationComponent.h"
#include "Horde/HBHordePoolSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

AHBStressTestZombie::AHBStressTestZombie()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.0f;

	// 컨트롤러 없이 움직이도록 (AI 비용 제외하고 이동+복제 비용만 측정)
	AutoPossessAI = EAutoPossessAI::Disabled;
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->bRunPhysicsWithNoController = true;
		Move->bOrientRotationToMovement = true;
		Move->MaxWalkSpeed = 350.0f;
	}
	bUseControllerRotationYaw = false;

	Optimization = CreateDefaultSubobject<UHBHordeOptimizationComponent>(TEXT("HordeOptimization"));

	MaxHealth = 100.0f;
	CurrentHealth = MaxHealth;
}

void AHBStressTestZombie::BeginPlay()
{
	Super::BeginPlay();

	if (bShowCapsuleInGame)
	{
		GetCapsuleComponent()->SetHiddenInGame(false);
	}
	RetargetTimer = FMath::FRand() * RetargetInterval; // 재탐색 타이밍 분산
}

void AHBStressTestZombie::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority())
	{
		return;
	}

	RetargetTimer -= DeltaSeconds;
	if (RetargetTimer <= 0.0f)
	{
		RetargetTimer = RetargetInterval;
		UpdateTarget();
	}

	const AActor* Target = TargetActor ? TargetActor.Get() : CurrentTarget.Get();
	if (!Target)
	{
		return;
	}

	FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	ToTarget.Z = 0.0;
	if (ToTarget.SizeSquared() > FMath::Square(StopDistance))
	{
		AddMovementInput(ToTarget.GetSafeNormal());
	}
}

void AHBStressTestZombie::UpdateTarget()
{
	if (TargetActor)
	{
		return;
	}

	AActor* Best = nullptr;
	double BestDistSq = TNumericLimits<double>::Max();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn)
		{
			continue;
		}
		const double DistSq = FVector::DistSquared(Pawn->GetActorLocation(), GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Pawn;
		}
	}
	CurrentTarget = Best;
}

void AHBStressTestZombie::ApplyHordeDamage_Implementation(const FHordeDamageInfo& DamageInfo)
{
	Super::ApplyHordeDamage_Implementation(DamageInfo);

	if (HasAuthority() && CurrentHealth <= 0.0f)
	{
		Die();
	}
}

void AHBStressTestZombie::Die()
{
	UHBHordePoolSubsystem* Pool = GetWorld() ? GetWorld()->GetSubsystem<UHBHordePoolSubsystem>() : nullptr;
	if (Pool && Pool->IsActorActive(this))
	{
		Pool->ReleaseActor(this);
	}
	else
	{
		Destroy();
	}
}

void AHBStressTestZombie::OnAcquiredFromPool_Implementation()
{
	CurrentHealth = MaxHealth;
	CurrentTarget.Reset();
	RetargetTimer = 0.0f;
}

void AHBStressTestZombie::OnReturnedToPool_Implementation()
{
	CurrentTarget.Reset();
}
