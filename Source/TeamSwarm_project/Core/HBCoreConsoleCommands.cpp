// Core 테스트용 콘솔 명령. 서버(리슨 서버 호스트) 창의 콘솔(~)에서 입력.
//   HB.Core.Status              : 매치 상태와 플레이어별 체력·생존 상태 출력
//   HB.Core.StartMatch          : 매치 즉시 시작
//   HB.Core.EndMatch win|lose   : 매치 종료
//   HB.Core.Damage <양> [번호]  : 플레이어 번호(0부터, 생략 시 전원)에게 데미지
//   HB.Core.Revive [번호]       : 다운된 플레이어 소생 (생략 시 전원)
//   HB.Core.Respawn             : 사망한 플레이어 리스폰
//   HB.Core.Objective <양>      : 목표물에 데미지

#include "Core/HBGameMode.h"
#include "Core/HBGameState.h"
#include "Core/HBPlayerState.h"
#include "Core/HBCharacterBase.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace HBCoreConsole
{
	static AHBGameMode* GetGameMode(UWorld* World)
	{
		AHBGameMode* GM = World ? World->GetAuthGameMode<AHBGameMode>() : nullptr;
		if (!GM)
		{
			UE_LOG(LogHBCore, Warning, TEXT("[HB.Core] AHBGameMode 가 없습니다. 클라이언트 창이거나 다른 GameMode 로 실행 중입니다."));
		}
		return GM;
	}

	/** Index 가 INDEX_NONE 이면 전원 */
	static TArray<AHBPlayerState*> GetPlayers(UWorld* World, int32 Index)
	{
		TArray<AHBPlayerState*> Result;
		const AGameStateBase* GS = World->GetGameState();
		if (!GS)
		{
			return Result;
		}
		for (int32 i = 0; i < GS->PlayerArray.Num(); ++i)
		{
			if (AHBPlayerState* PS = Cast<AHBPlayerState>(GS->PlayerArray[i]))
			{
				if (Index == INDEX_NONE || Index == i)
				{
					Result.Add(PS);
				}
			}
		}
		return Result;
	}

	static int32 ParseIndex(const TArray<FString>& Args, int32 ArgPos)
	{
		return Args.IsValidIndex(ArgPos) ? FCString::Atoi(*Args[ArgPos]) : INDEX_NONE;
	}

	static void Status(const TArray<FString>& Args, UWorld* World)
	{
		const AHBGameState* GS = World ? World->GetGameState<AHBGameState>() : nullptr;
		if (!GS)
		{
			UE_LOG(LogHBCore, Warning, TEXT("[HB.Core] AHBGameState 가 없습니다."));
			return;
		}
		UE_LOG(LogHBCore, Display, TEXT("[HB.Core] 매치 %s / 웨이브 %d / 남은 적 %d / 목표물 %.0f/%.0f / 인원 %d"),
			*UEnum::GetValueAsString(GS->MatchState), GS->CurrentWave, GS->RemainingEnemies,
			GS->ObjectiveHealth, GS->MaxObjectiveHealth, GS->PlayerArray.Num());

		int32 i = 0;
		for (AHBPlayerState* PS : GetPlayers(World, INDEX_NONE))
		{
			const AHBCharacterBase* Character = PS->GetPawn<AHBCharacterBase>();
			UE_LOG(LogHBCore, Display, TEXT("[HB.Core]  #%d %s: %s, 체력 %s, 킬 %d, 사망까지 %.1f초"),
				i++, *PS->GetPlayerName(), *UEnum::GetValueAsString(PS->LifeState),
				Character ? *FString::Printf(TEXT("%.0f/%.0f"), Character->CurrentHealth, Character->MaxHealth) : TEXT("(폰 없음)"),
				PS->KillCount, PS->GetBleedOutTimeRemaining());
		}
	}

	static void StartMatch(const TArray<FString>& Args, UWorld* World)
	{
		if (AHBGameMode* GM = GetGameMode(World))
		{
			GM->StartMatch();
		}
	}

	static void EndMatch(const TArray<FString>& Args, UWorld* World)
	{
		if (AHBGameMode* GM = GetGameMode(World))
		{
			GM->EndMatch(Args.Num() > 0 && Args[0].Equals(TEXT("win"), ESearchCase::IgnoreCase));
		}
	}

	static void Damage(const TArray<FString>& Args, UWorld* World)
	{
		if (!GetGameMode(World))
		{
			return;
		}
		FHordeDamageInfo Info;
		Info.BaseDamage = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 50.0f;

		for (AHBPlayerState* PS : GetPlayers(World, ParseIndex(Args, 1)))
		{
			if (AHBCharacterBase* Character = PS->GetPawn<AHBCharacterBase>())
			{
				IDamageable::Execute_ApplyHordeDamage(Character, Info);
			}
			else
			{
				UE_LOG(LogHBCore, Warning, TEXT("[HB.Core] %s 의 폰이 AHBCharacterBase 가 아닙니다."), *PS->GetPlayerName());
			}
		}
		Status(Args, World);
	}

	static void Revive(const TArray<FString>& Args, UWorld* World)
	{
		AHBGameMode* GM = GetGameMode(World);
		if (!GM)
		{
			return;
		}
		for (AHBPlayerState* PS : GetPlayers(World, ParseIndex(Args, 0)))
		{
			GM->RevivePlayer(PS->GetOwningController());
		}
		Status(Args, World);
	}

	static void Respawn(const TArray<FString>& Args, UWorld* World)
	{
		if (AHBGameMode* GM = GetGameMode(World))
		{
			GM->RespawnDeadPlayers();
			Status(Args, World);
		}
	}

	static void Objective(const TArray<FString>& Args, UWorld* World)
	{
		if (AHBGameMode* GM = GetGameMode(World))
		{
			GM->DamageObjective(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 100.0f);
			Status(Args, World);
		}
	}

	static FAutoConsoleCommandWithWorldAndArgs StatusCmd(TEXT("HB.Core.Status"),
		TEXT("HB.Core.Status - 매치와 플레이어 상태 출력"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Status));

	static FAutoConsoleCommandWithWorldAndArgs StartMatchCmd(TEXT("HB.Core.StartMatch"),
		TEXT("HB.Core.StartMatch - 매치 즉시 시작 (서버)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&StartMatch));

	static FAutoConsoleCommandWithWorldAndArgs EndMatchCmd(TEXT("HB.Core.EndMatch"),
		TEXT("HB.Core.EndMatch win|lose - 매치 종료 (서버)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&EndMatch));

	static FAutoConsoleCommandWithWorldAndArgs DamageCmd(TEXT("HB.Core.Damage"),
		TEXT("HB.Core.Damage <Amount> [PlayerIndex] - 플레이어에게 데미지 (서버)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Damage));

	static FAutoConsoleCommandWithWorldAndArgs ReviveCmd(TEXT("HB.Core.Revive"),
		TEXT("HB.Core.Revive [PlayerIndex] - 다운된 플레이어 소생 (서버)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Revive));

	static FAutoConsoleCommandWithWorldAndArgs RespawnCmd(TEXT("HB.Core.Respawn"),
		TEXT("HB.Core.Respawn - 사망한 플레이어 리스폰 (서버)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Respawn));

	static FAutoConsoleCommandWithWorldAndArgs ObjectiveCmd(TEXT("HB.Core.Objective"),
		TEXT("HB.Core.Objective <Amount> - 목표물에 데미지 (서버)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Objective));
}
