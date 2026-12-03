#pragma once

#include "CoreMinimal.h"
#include "Object/JY_Action.h"
#include "JY_FadeOutAction.generated.h"

/* 서서히 사라짐 — 태그 단 이펙트는 새로 안 뿜고 남은 입자만 사라지고, 바닥 데칼은 흐려진다 (장판이 끝날 때) */
UCLASS(meta = (DisplayName = "Fade Out"))
class UJY_FadeOutAction : public UJY_Action
{
	GENERATED_BODY()

public:
	virtual void OnClientEnter(AJY_Object* Object, bool bCatchUp) override;

private:
	/* 설정값 */

	/* 사라지게 할 부품의 Component Tags — 이 태그를 단 나이아가라·데칼 전부 */
	UPROPERTY(EditAnywhere, Category = "JY|FadeOut")
	FName PartTag;

	/* 데칼이 흐려지는 시간 (초) — 물체의 사라지기까지 시간(DestroyDelaySeconds)보다 짧게 */
	UPROPERTY(EditAnywhere, Category = "JY|FadeOut", Meta = (ClampMin = "0.1"))
	float FadeSeconds = 1.5f;
};
