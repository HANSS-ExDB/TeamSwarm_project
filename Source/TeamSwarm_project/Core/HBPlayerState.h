// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "HBPlayerState.generated.h"

UCLASS()
class TEAMSWARM_PROJECT_API AHBPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Player")
	bool bIsIncapacitated = false;

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Player")
	bool bIsAllyBot = false;

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Stats")
	int32 KillCount = 0;
};
