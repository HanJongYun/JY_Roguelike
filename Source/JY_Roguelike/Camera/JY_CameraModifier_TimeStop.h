#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "JY_CameraModifier_TimeStop.generated.h"

/* 시간 멈춤 연출 — 카메라가 캐릭터 쪽으로 다가가고 화면이 회색이 된다 */
UCLASS()
class UJY_CameraModifier_TimeStop : public UCameraModifier
{
	GENERATED_BODY()

public:
	UJY_CameraModifier_TimeStop();

protected:
	virtual void ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV) override;
	virtual void ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings) override;

protected:
	/* 설정값 — 다가가는 시간은 AlphaInTime, 돌아오는 시간은 AlphaOutTime */

	/* 다가간 끝 카메라 거리 배율 (0.75 = 75%) */
	UPROPERTY(EditDefaultsOnly, Category = "JY", Meta = (ClampMin = "0.1", ClampMax = "1"))
	float DistanceScale = 0.75f;

	/* 멈춘 동안 화면 채도 (0 = 완전 회색) */
	UPROPERTY(EditDefaultsOnly, Category = "JY", Meta = (ClampMin = "0", ClampMax = "1"))
	float ScreenSaturation = 0.1f;
};
