#include "Horde/HBHordeSpawnPoint.h"
#include "Components/ArrowComponent.h"
#include "Components/SceneComponent.h"

AHBHordeSpawnPoint::AHBHordeSpawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

#if WITH_EDITORONLY_DATA
	Arrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	if (Arrow)
	{
		Arrow->SetupAttachment(RootComponent);
		Arrow->ArrowColor = FColor::Red;
		Arrow->ArrowSize = 2.0f;
	}
#endif
}

FTransform AHBHordeSpawnPoint::GetRandomSpawnTransform() const
{
	const FVector2D Offset = FMath::RandPointInCircle(SpawnRadius);
	const FVector Location = GetActorLocation() + FVector(Offset.X, Offset.Y, 0.0);
	return FTransform(GetActorRotation(), Location);
}
