// Fill out your copyright notice in the Description page of Project Settings.


#include "MonsterCharacters/MonsterAIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Core/HBCharacterBase.h"

const FName AMonsterAIController::TargetActorKeyName(TEXT("TargetActor"));

AMonsterAIController::AMonsterAIController()
{
	// AI 컨트롤러는 서버에만 존재하므로 불필요한 Tick 비활성화
	PrimaryActorTick.bCanEverTick = false;
}

void AMonsterAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// AI 의사결정은 반드시 서버 권한에서만 수행
	if (!HasAuthority() || !InPawn)
	{
		return;
	}

	// 지정된 Behavior Tree가 있으면 블랙보드 초기화 후 실행
	if (BehaviorTreeAsset)
	{
		RunBehaviorTree(BehaviorTreeAsset);
	}

	// 0.5초 주기로 가장 가까운 플레이어 타겟 탐색 타이머 시작
	GetWorldTimerManager().SetTimer(
		TargetUpdateTimerHandle,
		this,
		&AMonsterAIController::UpdateClosestTarget,
		TargetUpdateInterval,
		true,
		0.1f // 스폰 직후 첫 탐색은 0.1초 뒤에 빠르게 수행
	);
}

void AMonsterAIController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(TargetUpdateTimerHandle);
	Super::OnUnPossess();
}

void AMonsterAIController::UpdateClosestTarget()
{
	APawn* ControlledPawn = GetPawn();
	UBlackboardComponent* BBComp = GetBlackboardComponent();
	if (!ControlledPawn || !BBComp)
	{
		return;
	}

	AGameStateBase* GameState = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!GameState)
	{
		return;
	}

	const FVector MyLocation = ControlledPawn->GetActorLocation();
	AActor* ClosestTarget = nullptr;
	float MinDistSq = FLT_MAX;

	// 접속 중인 플레이어(봇 포함) 중 살아 있는 가장 가까운 대상 탐색
	for (APlayerState* PS : GameState->PlayerArray)
	{
		if (!PS)
		{
			continue;
		}

		AHBCharacterBase* PlayerChar = Cast<AHBCharacterBase>(PS->GetPawn());
		if (!PlayerChar || PlayerChar->CurrentHealth <= 0.0f)
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(MyLocation, PlayerChar->GetActorLocation());
		if (DistSq < MinDistSq)
		{
			MinDistSq = DistSq;
			ClosestTarget = PlayerChar;
		}
	}

	// TODO (Phase 5~6): 추격 가능한 플레이어가 없으면 중앙 거점 목표물(AObjectiveActor)을 타겟으로 설정

	BBComp->SetValueAsObject(TargetActorKeyName, ClosestTarget);
}
