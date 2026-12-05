// 매치 흐름과 플레이어 생존 상태 공용 타입. 여러 파트(UI, Horde, Monster AI 등)가 참조한다.

#pragma once

#include "CoreMinimal.h"
#include "HBMatchTypes.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogHBCore, Log, All);

/** 매치 진행 상태. AHBGameState 에 복제된다 */
UENUM(BlueprintType)
enum class EHBMatchState : uint8
{
	WaitingToStart	UMETA(DisplayName = "대기"),
	InProgress		UMETA(DisplayName = "진행 중"),
	Victory			UMETA(DisplayName = "승리"),
	Defeat			UMETA(DisplayName = "패배")
};

/** 플레이어 생존 상태. AHBPlayerState 에 복제된다 */
UENUM(BlueprintType)
enum class EHBPlayerLifeState : uint8
{
	Alive	UMETA(DisplayName = "생존"),
	Downed	UMETA(DisplayName = "다운"),
	Dead	UMETA(DisplayName = "사망")
};
