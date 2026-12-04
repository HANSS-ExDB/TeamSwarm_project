#include "Horde/HBHordeOptimizationComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"

UHBHordeOptimizationComponent::UHBHordeOptimizationComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

void UHBHordeOptimizationComponent::OnRegister()
{
	Super::OnRegister();

	// 네트워크 설정은 첫 복제 전에 들어가야 하므로 등록 시점에도 적용
	ApplySettings();
}

void UHBHordeOptimizationComponent::BeginPlay()
{
	Super::BeginPlay();
	ApplySettings();
}

void UHBHordeOptimizationComponent::ApplySettings()
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	Owner->SetNetUpdateFrequency(Settings.NetUpdateFrequency);
	Owner->SetMinNetUpdateFrequency(FMath::Min(Settings.MinNetUpdateFrequency, Settings.NetUpdateFrequency));
	Owner->SetNetCullDistanceSquared(FMath::Square(Settings.NetCullDistance));

	ACharacter* Character = Cast<ACharacter>(Owner);
	if (!Character)
	{
		return;
	}

	if (!Settings.CapsuleCollisionProfile.IsNone())
	{
		Character->GetCapsuleComponent()->SetCollisionProfileName(Settings.CapsuleCollisionProfile);
	}
	if (!Settings.MeshCollisionProfile.IsNone() && Character->GetMesh())
	{
		Character->GetMesh()->SetCollisionProfileName(Settings.MeshCollisionProfile);
	}

	if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
	{
		Move->SetAvoidanceEnabled(Settings.bUseRVOAvoidance);
		Move->bEnablePhysicsInteraction = Settings.bEnablePhysicsInteraction;
		Move->bAlwaysCheckFloor = Settings.bAlwaysCheckFloor;
	}

	if (USkeletalMeshComponent* Mesh = Character->GetMesh())
	{
		Mesh->VisibilityBasedAnimTickOption = Settings.VisibilityBasedAnimTickOption;
		Mesh->bEnableUpdateRateOptimizations = Settings.bEnableUpdateRateOptimizations;
		if (Settings.bDisableShadows)
		{
			Mesh->SetCastShadow(false);
		}
	}
}
