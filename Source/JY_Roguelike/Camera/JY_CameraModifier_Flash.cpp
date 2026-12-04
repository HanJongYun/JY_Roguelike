#include "Camera/JY_CameraModifier_Flash.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_CameraModifier_Flash)

UJY_CameraModifier_Flash::UJY_CameraModifier_Flash()
{
	/* 번쩍임은 바로 켜지고 짧게 빠진다 */
	AlphaInTime = 0.0f;
	AlphaOutTime = 0.05f;
}

// [OwnClient]
void UJY_CameraModifier_Flash::ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings) //override
{
	PostProcessBlendWeight = Alpha;
	PostProcessSettings.bOverride_ColorGain = true;
	PostProcessSettings.ColorGain = FVector4(Brightness, Brightness, Brightness, 1.0f);
}
