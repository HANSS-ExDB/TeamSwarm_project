#include "Core/HBPlayerController.h"
#include "Core/HBPlayerState.h"
#include "Interfaces/Interactable.h"
#include "Types/HBMatchTypes.h"

void AHBPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		InitLocalHUD();
	}
}

void AHBPlayerController::RequestInteract(AActor* Target)
{
	if (!Target)
	{
		return;
	}
	if (HasAuthority())
	{
		ExecuteInteract(Target);
	}
	else
	{
		Server_Interact(Target);
	}
}

void AHBPlayerController::Server_Interact_Implementation(AActor* Target)
{
	ExecuteInteract(Target);
}

bool AHBPlayerController::ExecuteInteract(AActor* Target)
{
	APawn* MyPawn = GetPawn();
	if (!MyPawn || !IsValid(Target) || !Target->Implements<UInteractable>())
	{
		return false;
	}

	// 다운·사망 상태에서는 상호작용 불가
	const AHBPlayerState* PS = GetPlayerState<AHBPlayerState>();
	if (PS && !PS->IsAlive())
	{
		return false;
	}

	// 클라이언트가 보낸 대상은 신뢰하지 않고 거리를 서버에서 다시 확인 (약간의 지연 여유 포함)
	const float Allowed = MaxInteractDistance * 1.2f;
	if (FVector::DistSquared(MyPawn->GetActorLocation(), Target->GetActorLocation()) > FMath::Square(Allowed))
	{
		UE_LOG(LogHBCore, Verbose, TEXT("상호작용 거부: 거리 초과 (%s)"), *Target->GetName());
		return false;
	}

	if (!IInteractable::Execute_CanInteract(Target, MyPawn))
	{
		return false;
	}

	IInteractable::Execute_Interact(Target, MyPawn);
	return true;
}
