#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "JY_CameraModifier_Desaturate.generated.h"

/* 화면 색을 빼서 회색으로 만든다 */
UCLASS()
class UJY_CameraModifier_Desaturate : public UCameraModifier
{
	GENERATED_BODY()

public:
	UJY_CameraModifier_Desaturate();

protected:
	virtual void ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings) override;

protected:
	/* 설정값 — 회색이 되는 시간은 AlphaInTime, 돌아오는 시간은 AlphaOutTime */

	/* 화면 채도 (0 = 완전 회색) */
	UPROPERTY(EditDefaultsOnly, Category = "JY", Meta = (ClampMin = "0", ClampMax = "1"))
	float ScreenSaturation = 0.1f;
};
