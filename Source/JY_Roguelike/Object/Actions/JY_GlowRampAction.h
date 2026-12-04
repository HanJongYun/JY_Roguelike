#pragma once

#include "CoreMinimal.h"
#include "Object/JY_Action.h"
#include "JY_GlowRampAction.generated.h"

class UMaterialInterface;

/* 발동 예고 동안 부품이 점점 달아올라 빛나게 한다 (폭발 통) — PreActive 상태에 둔다 */
UCLASS(meta = (DisplayName = "Glow Ramp"))
class UJY_GlowRampAction : public UJY_Action
{
	GENERATED_BODY()

public:
	virtual void OnClientEnter(AJY_Object* Object, bool bCatchUp) override;
	virtual void OnClientExit(AJY_Object* Object) override;

private:
	/* 설정값 */

	/* 빛낼 메시 부품의 Component Tags — 비우면 루트 */
	UPROPERTY(EditAnywhere, Category = "JY|GlowRamp")
	FName MeshPartTag;

	/* 메시 위에 덮어 그릴 재질 (M_JY_GlowRamp) — 시작 시각부터 길이 동안 스스로 밝아진다 */
	UPROPERTY(EditAnywhere, Category = "JY|GlowRamp")
	TObjectPtr<UMaterialInterface> GlowMaterial;

	/* 재질의 시작 시각 값 이름 */
	UPROPERTY(EditAnywhere, Category = "JY|GlowRamp")
	FName StartTimeParameterName = TEXT("GlowStartTime");

	/* 재질의 길이 값 이름 — 물체의 ActivationDelay를 넣는다 */
	UPROPERTY(EditAnywhere, Category = "JY|GlowRamp")
	FName DurationParameterName = TEXT("GlowSeconds");
};
