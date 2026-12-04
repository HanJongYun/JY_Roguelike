#include "Camera/JY_CameraModifier_TimeStop.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_CameraModifier_TimeStop)

UJY_CameraModifier_TimeStop::UJY_CameraModifier_TimeStop()
{
	/* 멈춘 0.5초 동안 천천히 다가가고, 칼 넣는 순간 거의 한 번에 돌아온다 */
	AlphaInTime = 0.5f;
	AlphaOutTime = 0.05f;
}

// [OwnClient]
void UJY_CameraModifier_TimeStop::ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV) //override
{
	const AActor* ViewTarget = GetViewTarget();
	if (ViewTarget == nullptr)
		return;

	/* 처음에 빨리 다가가고 끝에서 느려지게 */
	const float EasedAlpha = FMath::InterpEaseOut(0.0f, 1.0f, Alpha, 2.0f);
	const FVector TargetLocation = ViewTarget->GetActorLocation();
	const FVector ZoomedLocation = TargetLocation + (ViewLocation - TargetLocation) * DistanceScale;
	NewViewLocation = FMath::Lerp(ViewLocation, ZoomedLocation, EasedAlpha);
}

// [OwnClient]
void UJY_CameraModifier_TimeStop::ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings) //override
{
	PostProcessBlendWeight = Alpha;
	PostProcessSettings.bOverride_ColorSaturation = true;
	PostProcessSettings.ColorSaturation = FVector4(ScreenSaturation, ScreenSaturation, ScreenSaturation, 1.0f);
}
