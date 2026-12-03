#pragma once

#include "CoreMinimal.h"
#include "Object/JY_Action.h"
#include "ActiveGameplayEffectHandle.h"
#include "Combat/JY_CombatTypes.h"
#include "JY_AreaBuffAction.generated.h"

class UGameplayEffect;

/* 범위 안 플레이어에게 버프 GE — 들어오면 걸고 나가거나 상태가 끝나면 뗀다 (내려찍기 영역) */
UCLASS(meta = (DisplayName = "Area Buff"))
class UJY_AreaBuffAction : public UJY_Action
{
	GENERATED_BODY()

public:
	virtual void OnServerEnter(AJY_Object* Object) override;
	virtual void OnServerExit(AJY_Object* Object) override;

private:
	/* [Server] 범위 안 플레이어를 다시 모아 새로 들어온 쪽은 걸고 나간 쪽은 뗀다 */
	void RefreshBuffTargets();

	/* [Server] 건 버프를 모두 뗀다 */
	void RemoveAllBuffs();

private:
	/* 설정값 */

	/* 거는 GE (무한 지속 — 떼는 건 이 Action이 한다) */
	UPROPERTY(EditAnywhere, Category = "JY|AreaBuff")
	TSubclassOf<UGameplayEffect> BuffEffect;

	/* 범위 — 공격과 같은 판정 모양 */
	UPROPERTY(EditAnywhere, Category = "JY|AreaBuff")
	FJY_HitShape HitShape;

	/* 들어오고 나감을 확인하는 간격 (초) */
	UPROPERTY(EditAnywhere, Category = "JY|AreaBuff", Meta = (ClampMin = "0.05"))
	float CheckIntervalSeconds = 0.2f;

private:
	TWeakObjectPtr<AJY_Object> OwnerObject;

	/* 버프를 건 플레이어 → 뗄 때 쓸 GE 핸들 */
	TMap<TWeakObjectPtr<APawn>, FActiveGameplayEffectHandle> BuffHandles;

	FTimerHandle CheckTimerHandle;
};
