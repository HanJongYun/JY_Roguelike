#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityWorldReticle.h"
#include "JY_DecalReticle.generated.h"

class UDecalComponent;

/* 바닥에 그리는 조준 원 — 재질은 BP_JY_Reticle_*에서 */
UCLASS(Blueprintable)
class AJY_DecalReticle : public AGameplayAbilityWorldReticle
{
	GENERATED_BODY()

public:
	AJY_DecalReticle(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

public:
	/* 원 반지름 (cm) */
	void SetRadius(float Radius);

	/* 원 색 — 링 재질의 색 파라미터 */
	void SetColor(const FLinearColor& Color);

private:
	/* 바닥 굴곡을 따라가게 데칼로 */
	UPROPERTY(VisibleAnywhere, Category = "JY|Reticle")
	TObjectPtr<UDecalComponent> RingDecal;

	/* 설정값 — BP_JY_Reticle_* 의 Class Defaults */

	/* 링 재질의 색 파라미터 이름 (M_JY_ZoneRing = Color) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Reticle")
	FName ColorParameterName = TEXT("Color");
};
