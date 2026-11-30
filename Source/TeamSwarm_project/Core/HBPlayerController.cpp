// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/HBPlayerController.h"

void AHBPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		InitLocalHUD();
	}
}
