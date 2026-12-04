#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "JY_CameraModifier_Zoom.generated.h"

/* 카메라가 지금 각도 그대로 캐릭터 쪽으로 다가간다 */
UCLASS()
class UJY_CameraModifier_Zoom : public UCameraModifier
{
	GENERATED_BODY()

public:
	UJY_CameraModifier_Zoom();

protected:
	virtual void ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV) override;

protected:
	/* 설정값 — 다가가는 시간은 AlphaInTime, 돌아오는 시간은 AlphaOutTime */

	/* 다가간 끝 카메라 거리 배율 (0.85 = 85%) */
	UPROPERTY(EditDefaultsOnly, Category = "JY", Meta = (ClampMin = "0.1", ClampMax = "1"))
	float DistanceScale = 0.85f;
};
