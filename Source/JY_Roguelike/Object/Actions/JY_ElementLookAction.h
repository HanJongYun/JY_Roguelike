#pragma once

#include "CoreMinimal.h"
#include "Object/JY_Action.h"
#include "GameplayTagContainer.h"
#include "JY_ElementLookAction.generated.h"

/* 속성 하나의 모습 — 링 색과 함께 켤 이펙트 부품 */
USTRUCT(BlueprintType)
struct FJY_ElementLook
{
	GENERATED_BODY()

	/* 링 데칼 재질의 색 */
	UPROPERTY(EditAnywhere)
	FLinearColor RingColor = FLinearColor::White;

	/* 켤 이펙트 부품의 Component Tags (비우면 없음) — BP에 꺼 둔(Auto Activate 끔) 불꽃 등 */
	UPROPERTY(EditAnywhere)
	FName EffectPartTag;
};

/* 물체 속성(놓은 스킬의 축복)에 맞춰 링 색을 바꾸고 이펙트 부품을 켠다 — 영역 BP 하나로 기본·불·빙결·감전 */
UCLASS(meta = (DisplayName = "Element Look"))
class UJY_ElementLookAction : public UJY_Action
{
	GENERATED_BODY()

public:
	virtual void OnClientEnter(AJY_Object* Object, bool bCatchUp) override;

private:
	/* 설정값 */

	/* 링 데칼 부품의 Component Tags */
	UPROPERTY(EditAnywhere, Category = "JY|ElementLook")
	FName RingPartTag;

	/* 링 재질의 색 파라미터 이름 (M_JY_ZoneRing = Color) */
	UPROPERTY(EditAnywhere, Category = "JY|ElementLook")
	FName ColorParameterName = TEXT("Color");

	/* 속성 없음 (축복 없음) */
	UPROPERTY(EditAnywhere, Category = "JY|ElementLook")
	FJY_ElementLook DefaultLook;

	/* 속성 (Element.*) → 모습. 없는 속성은 기본 모습 */
	UPROPERTY(EditAnywhere, Category = "JY|ElementLook", Meta = (Categories = "Element"))
	TMap<FGameplayTag, FJY_ElementLook> ElementLooks;
};
