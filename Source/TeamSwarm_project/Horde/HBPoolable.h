// 오브젝트 풀에서 재사용되는 액터가 구현하는 인터페이스 (선택 사항).
// 구현하지 않은 액터도 풀링은 되지만, 체력/AI 상태 초기화는 여기서 해야 한다.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "HBPoolable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UHBPoolable : public UInterface
{
	GENERATED_BODY()
};

class TEAMSWARM_PROJECT_API IHBPoolable
{
	GENERATED_BODY()

public:
	/** 풀에서 꺼내져 월드에 배치된 직후 (서버). 체력 리셋, AI 재시작 등 */
	UFUNCTION(BlueprintNativeEvent, Category = "Horde|Pool")
	void OnAcquiredFromPool();

	/** 풀로 반납되기 직전 (서버). 타이머 정리, AI 정지 등 */
	UFUNCTION(BlueprintNativeEvent, Category = "Horde|Pool")
	void OnReturnedToPool();
};
