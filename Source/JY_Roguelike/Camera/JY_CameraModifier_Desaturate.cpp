#include "Camera/JY_CameraModifier_Desaturate.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_CameraModifier_Desaturate)

UJY_CameraModifier_Desaturate::UJY_CameraModifier_Desaturate()
{
	AlphaInTime = 0.15f;
	AlphaOutTime = 0.3f;
}

// [OwnClient]
void UJY_CameraModifier_Desaturate::ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings) //override
{
	PostProcessBlendWeight = Alpha;
	PostProcessSettings.bOverride_ColorSaturation = true;
	PostProcessSettings.ColorSaturation = FVector4(ScreenSaturation, ScreenSaturation, ScreenSaturation, 1.0f);
}
