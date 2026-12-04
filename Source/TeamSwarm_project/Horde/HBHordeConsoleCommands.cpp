// 스트레스 테스트용 콘솔 명령. 서버(리슨 서버 호스트) 창의 콘솔(~)에서 입력.
//   HB.Horde.Spawn 200                       : 더미 좀비 200마리 스폰
//   HB.Horde.Spawn 200 /Game/Path/BP_X.BP_X_C : 지정한 클래스로 스폰
//   HB.Horde.Clear                           : 활성 액터 전부 풀로 반납
//   HB.Horde.Stats                           : 풀 상태 출력
// 측정 시 함께 쓸 명령: stat unit, stat fps, stat net, stat game, stat anim

#include "Horde/HBHordePoolSubsystem.h"
#include "Horde/HBHordeSpawnPoint.h"
#include "Horde/HBStressTestZombie.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Engine/CollisionProfile.h"

namespace HBHordeConsole
{
	static UHBHordePoolSubsystem* GetServerPool(UWorld* World)
	{
		if (!World)
		{
			return nullptr;
		}
		if (World->GetNetMode() == NM_Client)
		{
			UE_LOG(LogTemp, Warning, TEXT("[HB.Horde] 클라이언트에서는 사용할 수 없습니다. 서버(호스트) 창에서 입력하세요."));
			return nullptr;
		}
		return World->GetSubsystem<UHBHordePoolSubsystem>();
	}

	static void Spawn(const TArray<FString>& Args, UWorld* World)
	{
		UHBHordePoolSubsystem* Pool = GetServerPool(World);
		if (!Pool)
		{
			return;
		}

		const int32 Count = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 100;

		UClass* SpawnClass = AHBStressTestZombie::StaticClass();
		if (Args.Num() > 1)
		{
			SpawnClass = LoadClass<AActor>(nullptr, *Args[1]);
			if (!SpawnClass)
			{
				UE_LOG(LogTemp, Warning, TEXT("[HB.Horde] 클래스를 찾을 수 없습니다: %s"), *Args[1]);
				return;
			}
		}

		TArray<AHBHordeSpawnPoint*> Points;
		for (TActorIterator<AHBHordeSpawnPoint> It(World); It; ++It)
		{
			if (It->bEnabled)
			{
				Points.Add(*It);
			}
		}

		// 스폰 포인트가 없으면 첫 플레이어 주변 링 모양으로 스폰
		FVector Center = FVector::ZeroVector;
		if (Points.Num() == 0)
		{
			if (APlayerController* PC = World->GetFirstPlayerController())
			{
				if (APawn* Pawn = PC->GetPawn())
				{
					Center = Pawn->GetActorLocation();
				}
			}
		}

		for (int32 i = 0; i < Count; ++i)
		{
			FTransform SpawnTransform;
			if (Points.Num() > 0)
			{
				SpawnTransform = Points[FMath::RandRange(0, Points.Num() - 1)]->GetRandomSpawnTransform();
			}
			else
			{
				const float Angle = FMath::FRand() * UE_TWO_PI;
				const float Radius = FMath::FRandRange(2000.0f, 4000.0f);
				SpawnTransform.SetLocation(Center + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0.0));
			}
			Pool->AcquireActor(SpawnClass, SpawnTransform);
		}

		UE_LOG(LogTemp, Display, TEXT("[HB.Horde] %s x%d 스폰. 활성 %d / 대기 %d"),
			*SpawnClass->GetName(), Count, Pool->GetActiveCount(), Pool->GetInactiveCount());
	}

	static void Clear(const TArray<FString>& Args, UWorld* World)
	{
		if (UHBHordePoolSubsystem* Pool = GetServerPool(World))
		{
			Pool->ReleaseAll();
			UE_LOG(LogTemp, Display, TEXT("[HB.Horde] 전부 반납. 활성 %d / 대기 %d"), Pool->GetActiveCount(), Pool->GetInactiveCount());
		}
	}

	static FString DescribeResponseToZombie(FName ProfileName)
	{
		FCollisionResponseTemplate Template;
		if (!UCollisionProfile::Get()->GetProfileTemplate(ProfileName, Template))
		{
			return TEXT("없음");
		}
		const ECollisionResponse Response = Template.ResponseToChannels.GetResponse(ECC_GameTraceChannel1);
		return Response == ECR_Ignore ? TEXT("Ignore") : Response == ECR_Overlap ? TEXT("Overlap") : TEXT("Block");
	}

	static void Stats(const TArray<FString>& Args, UWorld* World)
	{
		if (UHBHordePoolSubsystem* Pool = GetServerPool(World))
		{
			UE_LOG(LogTemp, Display, TEXT("[HB.Horde] 활성 %d / 대기 %d"), Pool->GetActiveCount(), Pool->GetInactiveCount());
		}

		// 콜리전 설정 확인: Zombie 채널(GameTraceChannel1)에 대한 각 프로필의 반응
		UE_LOG(LogTemp, Display, TEXT("[HB.Horde] Zombie 채널 반응 - Zombie: %s, ZombieMesh: %s, CharacterMesh: %s, Pawn: %s"),
			*DescribeResponseToZombie(TEXT("Zombie")), *DescribeResponseToZombie(TEXT("ZombieMesh")),
			*DescribeResponseToZombie(TEXT("CharacterMesh")), *DescribeResponseToZombie(TEXT("Pawn")));
	}

	static FAutoConsoleCommandWithWorldAndArgs SpawnCmd(
		TEXT("HB.Horde.Spawn"),
		TEXT("HB.Horde.Spawn <Count> [ClassPath] - 스트레스 테스트용 좀비 스폰 (서버)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Spawn));

	static FAutoConsoleCommandWithWorldAndArgs ClearCmd(
		TEXT("HB.Horde.Clear"),
		TEXT("HB.Horde.Clear - 활성 풀 액터 전부 반납 (서버)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Clear));

	static FAutoConsoleCommandWithWorldAndArgs StatsCmd(
		TEXT("HB.Horde.Stats"),
		TEXT("HB.Horde.Stats - 풀 상태 출력 (서버)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Stats));
}
