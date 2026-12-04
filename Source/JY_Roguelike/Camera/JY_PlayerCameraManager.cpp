#include "Camera/JY_PlayerCameraManager.h"
#include "Camera/CameraModifier.h"
#include "GameFramework/WorldSettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_PlayerCameraManager)

// [OwnClient]
/* 엔진은 전체 시간이 느려진 델타를 넘긴다(LevelTick.cpp:1847) — 되돌려서 연출 섞기·흔들림·시간 정한 연출이 실제 시간으로 돈다 */
void AJY_PlayerCameraManager::UpdateCamera(float DeltaTime) //override
{
	const AWorldSettings* WorldSettings = GetWorldSettings();
	const float RealDeltaTime = DeltaTime / WorldSettings->GetEffectiveTimeDilation();

	TArray<UCameraModifier*> ExpiredEffects;
	for (TPair<TObjectPtr<UCameraModifier>, float>& TimedEffect : TimedEffectSeconds)
	{
		TimedEffect.Value -= RealDeltaTime;
		if (TimedEffect.Value <= 0.0f)
		{
			ExpiredEffects.Add(TimedEffect.Key);
		}
	}

	for (UCameraModifier* ExpiredEffect : ExpiredEffects)
	{
		TimedEffectSeconds.Remove(ExpiredEffect);
		ExpiredEffect->DisableModifier(false);
	}

	Super::UpdateCamera(RealDeltaTime);
}

// [OwnClient]
/* 같은 연출은 하나만 두고 다시 켠다 — 빠지던 중이면 그 자리에서 다시 들어온다 */
void AJY_PlayerCameraManager::AddCameraEffect(TSubclassOf<UCameraModifier> EffectClass, float Seconds)
{
	if (EffectClass == nullptr)
		return;

	UCameraModifier* CameraEffect = FindCameraModifierByClass(EffectClass);
	if (CameraEffect == nullptr)
	{
		CameraEffect = AddNewCameraModifier(EffectClass);
	}
	else
	{
		CameraEffect->EnableModifier();
	}

	if (Seconds > 0.0f)
	{
		TimedEffectSeconds.Add(CameraEffect, Seconds);
	}
}

// [OwnClient]
void AJY_PlayerCameraManager::RemoveCameraEffect(TSubclassOf<UCameraModifier> EffectClass)
{
	UCameraModifier* CameraEffect = FindCameraModifierByClass(EffectClass);
	if (CameraEffect == nullptr)
		return;

	TimedEffectSeconds.Remove(CameraEffect);
	CameraEffect->DisableModifier(false);
}
