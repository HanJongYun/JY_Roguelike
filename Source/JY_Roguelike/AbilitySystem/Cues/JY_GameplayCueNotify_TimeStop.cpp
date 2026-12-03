#include "AbilitySystem/Cues/JY_GameplayCueNotify_TimeStop.h"
#include "Mass/Core/JY_MassEnemySubsystem.h"
#include "Camera/CameraComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_GameplayCueNotify_TimeStop)

// [OwnClient] 큐는 데디 서버에서 안 돈다 — 서버 적 이동은 GA가 따로 늦춘다
bool UJY_GameplayCueNotify_TimeStop::OnActive_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const //override
{
	UWorld* World = MyTarget->GetWorld();
	UJY_MassEnemySubsystem* MassEnemySubsystem = World->GetSubsystem<UJY_MassEnemySubsystem>();
	MassEnemySubsystem->SetEnemyTimeScale(Parameters.RawMagnitude);

	SetScreenGray(MyTarget, true);
	return true;
}

// [OwnClient]
bool UJY_GameplayCueNotify_TimeStop::OnRemove_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const //override
{
	UWorld* World = MyTarget->GetWorld();
	UJY_MassEnemySubsystem* MassEnemySubsystem = World->GetSubsystem<UJY_MassEnemySubsystem>();
	MassEnemySubsystem->SetEnemyTimeScale(1.0f);

	SetScreenGray(MyTarget, false);
	return true;
}

// [OwnClient]
void UJY_GameplayCueNotify_TimeStop::SetScreenGray(AActor* MyTarget, bool bGray) const
{
	UCameraComponent* CameraComponent = MyTarget->FindComponentByClass<UCameraComponent>();
	if (CameraComponent == nullptr)
		return;

	FPostProcessSettings& PostProcessSettings = CameraComponent->PostProcessSettings;
	PostProcessSettings.bOverride_ColorSaturation = bGray;
	PostProcessSettings.ColorSaturation = FVector4(ScreenSaturation, ScreenSaturation, ScreenSaturation, 1.0f);
}
