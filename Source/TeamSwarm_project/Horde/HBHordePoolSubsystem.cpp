#include "Horde/HBHordePoolSubsystem.h"
#include "Horde/HBPoolable.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"

const FVector UHBHordePoolSubsystem::HiddenLocation(0.0, 0.0, -100000.0);

bool UHBHordePoolSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

AActor* UHBHordePoolSubsystem::AcquireActor(TSubclassOf<AActor> ActorClass, const FTransform& Transform)
{
	UWorld* World = GetWorld();
	if (!ActorClass || !World || World->GetNetMode() == NM_Client)
	{
		return nullptr;
	}

	AActor* Actor = nullptr;
	if (FHBPoolBucket* Bucket = Buckets.Find(ActorClass.Get()))
	{
		while (Bucket->Inactive.Num() > 0 && !Actor)
		{
			AActor* Candidate = Bucket->Inactive.Pop(EAllowShrinking::No);
			if (IsValid(Candidate))
			{
				Actor = Candidate;
			}
		}
	}

	if (!Actor)
	{
		Actor = SpawnNew(ActorClass.Get(), Transform);
		if (!Actor)
		{
			return nullptr;
		}
	}

	Activate(Actor, Transform);
	ActiveActors.Add(Actor);

	if (Actor->Implements<UHBPoolable>())
	{
		IHBPoolable::Execute_OnAcquiredFromPool(Actor);
	}
	return Actor;
}

void UHBHordePoolSubsystem::ReleaseActor(AActor* Actor)
{
	if (!IsValid(Actor) || !ActiveActors.Contains(Actor))
	{
		return;
	}

	if (Actor->Implements<UHBPoolable>())
	{
		IHBPoolable::Execute_OnReturnedToPool(Actor);
	}

	ActiveActors.Remove(Actor);
	Deactivate(Actor);
	Buckets.FindOrAdd(Actor->GetClass()).Inactive.Add(Actor);

	OnActorReleased.Broadcast(Actor);
}

void UHBHordePoolSubsystem::Prewarm(TSubclassOf<AActor> ActorClass, int32 Count)
{
	UWorld* World = GetWorld();
	if (!ActorClass || !World || World->GetNetMode() == NM_Client)
	{
		return;
	}

	FHBPoolBucket& Bucket = Buckets.FindOrAdd(ActorClass.Get());
	const int32 ToCreate = Count - Bucket.Inactive.Num();
	for (int32 i = 0; i < ToCreate; ++i)
	{
		if (AActor* Actor = SpawnNew(ActorClass.Get(), FTransform(HiddenLocation)))
		{
			Deactivate(Actor);
			Bucket.Inactive.Add(Actor);
		}
	}
}

void UHBHordePoolSubsystem::ReleaseAll()
{
	TArray<AActor*> ToRelease;
	for (const TObjectPtr<AActor>& Actor : ActiveActors)
	{
		ToRelease.Add(Actor.Get());
	}
	for (AActor* Actor : ToRelease)
	{
		ReleaseActor(Actor);
	}
}

int32 UHBHordePoolSubsystem::GetInactiveCount() const
{
	int32 Total = 0;
	for (const TPair<TObjectPtr<UClass>, FHBPoolBucket>& Pair : Buckets)
	{
		Total += Pair.Value.Inactive.Num();
	}
	return Total;
}

AActor* UHBHordePoolSubsystem::SpawnNew(UClass* ActorClass, const FTransform& Transform)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AActor* Actor = GetWorld()->SpawnActor<AActor>(ActorClass, Transform, Params);
	if (Actor)
	{
		Actor->OnDestroyed.AddDynamic(this, &UHBHordePoolSubsystem::HandlePooledActorDestroyed);
	}
	return Actor;
}

void UHBHordePoolSubsystem::Activate(AActor* Actor, const FTransform& Transform)
{
	Actor->SetActorTransform(Transform, false, nullptr, ETeleportType::ResetPhysics);
	Actor->SetActorHiddenInGame(false);
	Actor->SetActorEnableCollision(true);
	Actor->SetActorTickEnabled(true);

	if (ACharacter* Character = Cast<ACharacter>(Actor))
	{
		if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
		{
			Move->SetComponentTickEnabled(true);
			Move->SetMovementMode(MOVE_Walking);
		}
	}
}

void UHBHordePoolSubsystem::Deactivate(AActor* Actor)
{
	if (ACharacter* Character = Cast<ACharacter>(Actor))
	{
		if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
		{
			Move->StopMovementImmediately();
			Move->DisableMovement();
			Move->SetComponentTickEnabled(false);
		}
		if (AController* Controller = Character->GetController())
		{
			Controller->StopMovement();
		}
	}

	Actor->SetActorHiddenInGame(true);
	Actor->SetActorEnableCollision(false);
	Actor->SetActorTickEnabled(false);
	Actor->SetActorLocation(HiddenLocation, false, nullptr, ETeleportType::ResetPhysics);
}

void UHBHordePoolSubsystem::HandlePooledActorDestroyed(AActor* DestroyedActor)
{
	// 누군가 ReleaseActor 대신 Destroy 를 호출한 경우: 풀에서 빼고 반납 이벤트는 그대로 알려준다
	const bool bWasActive = ActiveActors.Remove(DestroyedActor) > 0;
	for (TPair<TObjectPtr<UClass>, FHBPoolBucket>& Pair : Buckets)
	{
		Pair.Value.Inactive.Remove(DestroyedActor);
	}
	if (bWasActive)
	{
		OnActorReleased.Broadcast(DestroyedActor);
	}
}
