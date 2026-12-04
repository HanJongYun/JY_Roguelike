#include "Camera/JY_CameraModifier_Zoom.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_CameraModifier_Zoom)

UJY_CameraModifier_Zoom::UJY_CameraModifier_Zoom()
{
	AlphaInTime = 0.6f;
	AlphaOutTime = 0.3f;
}

// [OwnClient]
void UJY_CameraModifier_Zoom::ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV) //override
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
