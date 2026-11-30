// Copyright Epic Games, Inc. All Rights Reserved.

#include "TeamSwarm_projectGameMode.h"
#include "TeamSwarm_projectCharacter.h"
#include "UObject/ConstructorHelpers.h"

ATeamSwarm_projectGameMode::ATeamSwarm_projectGameMode()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
}
