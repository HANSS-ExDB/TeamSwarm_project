// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/HBPlayerState.h"
#include "Net/UnrealNetwork.h"

void AHBPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHBPlayerState, bIsIncapacitated);
	DOREPLIFETIME(AHBPlayerState, bIsAllyBot);
	DOREPLIFETIME(AHBPlayerState, KillCount);
}

