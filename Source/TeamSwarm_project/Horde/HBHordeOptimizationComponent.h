// 대량 스폰되는 캐릭터(좀비)에 붙이는 경량화 설정 컴포넌트.
// 좀비 BP 에 추가만 하면 BeginPlay 때 이동/네트워크/애니메이션 설정을 일괄 적용한다.
// AI 행동과 무관한 "비용" 설정만 다루므로 Monster AI 파트 코드와 독립적으로 쓸 수 있다.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "HBHordeOptimizationComponent.generated.h"

USTRUCT(BlueprintType)
struct FHBHordeOptimizationSettings
{
	GENERATED_BODY()

	// ---- 네트워크 ----

	/** 초당 복제 횟수 상한 (기본 캐릭터는 100) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Network", meta = (ClampMin = "1"))
	float NetUpdateFrequency = 10.0f;

	/** 변화가 없을 때 내려갈 수 있는 최소 복제 빈도 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Network", meta = (ClampMin = "0.1"))
	float MinNetUpdateFrequency = 2.0f;

	/** 이 거리(cm) 밖의 클라이언트에는 복제하지 않음 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Network", meta = (ClampMin = "100"))
	float NetCullDistance = 8000.0f;

	// ---- 충돌 ----

	/** 캡슐에 적용할 콜리전 프로필. Zombie = 좀비끼리는 충돌하지 않음. 비우면 변경 안 함 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision")
	FName CapsuleCollisionProfile = TEXT("Zombie");

	/** 스켈레탈 메시에 적용할 콜리전 프로필. 비우면 변경 안 함 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision")
	FName MeshCollisionProfile = TEXT("ZombieMesh");

	// ---- 이동 ----

	/** RVO 회피는 수백 마리에서 비싸다. 기본 끔 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	bool bUseRVOAvoidance = false;

	/** 물리 오브젝트 밀기 등 상호작용 끔 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	bool bEnablePhysicsInteraction = false;

	/** 매 프레임 바닥 검사를 생략 (평지 위주 맵이면 끔) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	bool bAlwaysCheckFloor = false;

	// ---- 애니메이션 / 렌더 ----

	/** 화면에 안 보일 때 애니메이션 갱신 방식 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	EVisibilityBasedAnimTickOption VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickMontagesWhenNotRendered;

	/** URO: 거리에 따라 애니메이션 갱신 빈도를 낮춤 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	bool bEnableUpdateRateOptimizations = true;

	/** 그림자 끄기 (수백 마리 그림자는 비쌈) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Render")
	bool bDisableShadows = true;
};

UCLASS(ClassGroup = (Horde), meta = (BlueprintSpawnableComponent))
class TEAMSWARM_PROJECT_API UHBHordeOptimizationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHBHordeOptimizationComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Horde|Optimization")
	FHBHordeOptimizationSettings Settings;

	/** Settings 를 소유 액터에 적용. 런타임에 값을 바꿨다면 다시 호출 */
	UFUNCTION(BlueprintCallable, Category = "Horde|Optimization")
	void ApplySettings();

protected:
	virtual void OnRegister() override;
	virtual void BeginPlay() override;
};
