// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "MonsterAIController.generated.h"

class UBehaviorTree;
class UBlackboardComponent;

/**
 * 몬스터 개체의 의사결정을 담당하는 AI 컨트롤러
 * - 서버 권한(HasAuthority)에서만 Behavior Tree를 실행하고 타겟을 탐색합니다.
 * - 주기적으로 가장 가까운 생존 플레이어를 찾아 Blackboard의 TargetActor 키에 갱신합니다.
 */

UCLASS()
class TEAMSWARM_PROJECT_API AMonsterAIController : public AAIController
{
	GENERATED_BODY()

public:
	AMonsterAIController();

	// 블랙보드 키 이름 상수 (오타 방지용)
	static const FName TargetActorKeyName;	//	<- 절대 오타나면 안됨!!!!!


protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	// 에디터(BP_MonsterAIController 또는 디테일)에서 할당할 비헤이비어 트리 에셋
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;

	// 타겟 재탐색 주기 (초) - 수백 마리 연산 부하 방지를 위해 매 프레임이 아닌 타이머로 갱신
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI")
	float TargetUpdateInterval = 0.5f;

private:
	FTimerHandle TargetUpdateTimerHandle;

	// 현재 빙의된 몬스터 기준으로 가장 가까운 유효 타겟을 찾아 블랙보드에 기록
	void UpdateClosestTarget();
};
