#pragma once

#include "CoreMinimal.h"
#include "Object/JY_Action.h"
#include "GameplayTagContainer.h"
#include "JY_ElementLookAction.generated.h"

/* 속성 하나의 모습 — 켤 부품과 안내문 이름 */
USTRUCT(BlueprintType)
struct FJY_ElementLook
{
	GENERATED_BODY()

	/* 켤 부품의 Component Tags (비우면 없음) — BP에 꺼 둔(Auto Activate 끔·Visible 끔) 불꽃·문양·조명 */
	UPROPERTY(EditAnywhere)
	FName EffectPartTag;

	/* E키 안내문에 보일 이름 (예: 서리의 축복). 비우면 발동 범위 부품에 적은 이름 그대로 */
	UPROPERTY(EditAnywhere)
	FText InteractionName;
};

/* 물체 속성(놓은 스킬의 축복)에 맞는 부품을 켜고 안내문 이름을 바꾼다 — BP 하나로 기본·불·빙결·감전 */
UCLASS(meta = (DisplayName = "Element Look"))
class UJY_ElementLookAction : public UJY_Action
{
	GENERATED_BODY()

public:
	virtual void OnClientEnter(AJY_Object* Object, bool bCatchUp) override;

private:
	/* 설정값 */

	/* 속성 없음 (축복 없음) */
	UPROPERTY(EditAnywhere, Category = "JY|ElementLook")
	FJY_ElementLook DefaultLook;

	/* 속성 (Element.*) → 모습. 없는 속성은 기본 모습 */
	UPROPERTY(EditAnywhere, Category = "JY|ElementLook", Meta = (Categories = "Element"))
	TMap<FGameplayTag, FJY_ElementLook> ElementLooks;
};
