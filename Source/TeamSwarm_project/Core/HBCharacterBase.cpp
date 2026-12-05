#include "Core/HBCharacterBase.h"
#include "Core/HBGameMode.h"
#include "Core/HBPlayerState.h"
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

void AHBCharacterBase::SetHealth(float NewHealth)
{
	if (!HasAuthority())
	{
		return;
	}
	CurrentHealth = FMath::Clamp(NewHealth, 0.0f, MaxHealth);
	OnRep_Health();
}

void AHBCharacterBase::ApplyHordeDamage_Implementation(const FHordeDamageInfo& DamageInfo)
{
	if (!HasAuthority() || CurrentHealth <= 0.0f || DamageInfo.BaseDamage <= 0.0f)
	{
		return;
	}

	SetHealth(CurrentHealth - DamageInfo.BaseDamage);

	if (CurrentHealth <= 0.0f)
	{
		OnHealthDepleted(DamageInfo);
	}
}

void AHBCharacterBase::OnRep_Health()
{
	OnHealthChanged.Broadcast(this, CurrentHealth, MaxHealth);
}

void AHBCharacterBase::OnHealthDepleted(const FHordeDamageInfo& DamageInfo)
{
	// 플레이어만 GameMode 의 다운 규칙을 따른다. (AI 몬스터는 PlayerState 가 없음)
	if (GetPlayerState<AHBPlayerState>() == nullptr)
	{
		return;
	}
	if (AHBGameMode* GM = GetWorld()->GetAuthGameMode<AHBGameMode>())
	{
		GM->HandlePlayerHealthDepleted(GetController(), DamageInfo);
	}
}
