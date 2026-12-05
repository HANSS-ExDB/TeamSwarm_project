#include "Core/HBPlayerState.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/GameStateBase.h"

void AHBPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHBPlayerState, LifeState);
	DOREPLIFETIME(AHBPlayerState, BleedOutEndServerTime);
	DOREPLIFETIME(AHBPlayerState, bIsAllyBot);
	DOREPLIFETIME(AHBPlayerState, KillCount);
}

float AHBPlayerState::GetBleedOutTimeRemaining() const
{
	if (LifeState != EHBPlayerLifeState::Downed)
	{
		return 0.0f;
	}
	const AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	const float Now = GS ? GS->GetServerWorldTimeSeconds() : 0.0f;
	return FMath::Max(0.0f, BleedOutEndServerTime - Now);
}

void AHBPlayerState::SetLifeState(EHBPlayerLifeState NewState, float InBleedOutEndServerTime)
{
	if (!HasAuthority())
	{
		return;
	}
	BleedOutEndServerTime = (NewState == EHBPlayerLifeState::Downed) ? InBleedOutEndServerTime : 0.0f;
	if (LifeState == NewState)
	{
		return;
	}
	LifeState = NewState;
	OnRep_LifeState();
}

void AHBPlayerState::AddKill(int32 Amount)
{
	if (!HasAuthority() || Amount == 0)
	{
		return;
	}
	KillCount += Amount;
	OnRep_KillCount();
}

void AHBPlayerState::SetIsAllyBot(bool bNewIsAllyBot)
{
	if (HasAuthority())
	{
		bIsAllyBot = bNewIsAllyBot;
	}
}

void AHBPlayerState::OnRep_LifeState()
{
	UE_LOG(LogHBCore, Log, TEXT("[%s] %s 생존 상태 -> %s"),
		HasAuthority() ? TEXT("Server") : TEXT("Client"), *GetPlayerName(), *UEnum::GetValueAsString(LifeState));
	OnLifeStateChanged.Broadcast(this, LifeState);
}

void AHBPlayerState::OnRep_KillCount()
{
	OnKillCountChanged.Broadcast(KillCount);
}
