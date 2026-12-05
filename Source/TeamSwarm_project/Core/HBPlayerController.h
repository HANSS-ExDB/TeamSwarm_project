// 플레이어 컨트롤러. 로컬 HUD 초기화와, 클라이언트 → 서버 요청 경로(상호작용 등)를 담당한다.
// 클라이언트는 자기가 소유하지 않은 액터(문, 보급상자)에서 Server RPC 를 부를 수 없으므로 여기를 거친다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "HBPlayerController.generated.h"

UCLASS()
class TEAMSWARM_PROJECT_API AHBPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** 서버가 허용하는 상호작용 최대 거리(cm). 폰 위치 기준 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction", meta = (ClampMin = "50"))
	float MaxInteractDistance = 300.0f;

	/**
	 * 상호작용 요청. 클라이언트에서 불러도 서버에서 검증 후 IInteractable::Interact 를 실행한다.
	 * 대상 탐색(무엇을 바라보는지)은 호출하는 쪽(Player / Gameplay 파트)이 한다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void RequestInteract(AActor* Target);

protected:
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "UI")
	void InitLocalHUD();

	UFUNCTION(Server, Reliable)
	void Server_Interact(AActor* Target);

	/** 서버에서 실행. 생존 여부, 거리, CanInteract 를 확인한다 */
	bool ExecuteInteract(AActor* Target);
};
