// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/HBCharacterBase.h"
#include "Net/UnrealNetwork.h"

AHBCharacterBase::AHBCharacterBase()
{
	bReplicates = true;
}

void AHBCharacterBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHBCharacterBase, MaxHealth);
	DOREPLIFETIME(AHBCharacterBase, CurrentHealth);
	DOREPLIFETIME(AHBCharacterBase, bIsAiming);
}

void AHBCharacterBase::SetAiming(bool bNewAiming)
{
	bIsAiming = bNewAiming;
	if (!HasAuthority())
	{
		Server_SetAiming(bNewAiming);
	}
}

void AHBCharacterBase::Server_SetAiming_Implementation(bool bNewAiming)
{
	bIsAiming = bNewAiming;
}

void AHBCharacterBase::ApplyHordeDamage_Implementation(const FHordeDamageInfo& DamageInfo)
{
	if (!HasAuthority() || CurrentHealth <= 0.0f)
	{
		return;
	}

	CurrentHealth = FMath::Max(0.0f, CurrentHealth - DamageInfo.BaseDamage);
}

