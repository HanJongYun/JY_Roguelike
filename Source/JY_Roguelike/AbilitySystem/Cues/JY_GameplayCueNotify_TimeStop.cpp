#include "AbilitySystem/Cues/JY_GameplayCueNotify_TimeStop.h"
#include "Camera/JY_CameraModifier_Desaturate.h"
#include "Camera/JY_CameraModifier_Zoom.h"
#include "Camera/JY_PlayerCameraManager.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_GameplayCueNotify_TimeStop)

UJY_GameplayCueNotify_TimeStop::UJY_GameplayCueNotify_TimeStop()
{
	CameraEffects.Add(UJY_CameraModifier_Zoom::StaticClass());
	CameraEffects.Add(UJY_CameraModifier_Desaturate::StaticClass());
}

// [OwnClient] 시간 멈춤 노티파이 구간이 복제 없이 바로 붙인다 (UJY_AnimNotifyState_TimeStop)
bool UJY_GameplayCueNotify_TimeStop::OnActive_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const //override
{
	AJY_PlayerCameraManager* CameraManager = FindCameraManager(MyTarget);
	if (CameraManager == nullptr)
		return false;

	for (const TSubclassOf<UCameraModifier>& CameraEffect : CameraEffects)
	{
		CameraManager->AddCameraEffect(CameraEffect);
	}
	return true;
}

// [OwnClient]
bool UJY_GameplayCueNotify_TimeStop::OnRemove_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const //override
{
	AJY_PlayerCameraManager* CameraManager = FindCameraManager(MyTarget);
	if (CameraManager == nullptr)
		return false;

	for (const TSubclassOf<UCameraModifier>& CameraEffect : CameraEffects)
	{
		CameraManager->RemoveCameraEffect(CameraEffect);
	}
	return true;
}

// [OwnClient]
AJY_PlayerCameraManager* UJY_GameplayCueNotify_TimeStop::FindCameraManager(AActor* MyTarget)
{
	const APawn* TargetPawn = Cast<APawn>(MyTarget);
	if (TargetPawn == nullptr)
		return nullptr;

	const APlayerController* PlayerController = Cast<APlayerController>(TargetPawn->GetController());
	if (PlayerController == nullptr || PlayerController->IsLocalController() == false)
		return nullptr;

	return Cast<AJY_PlayerCameraManager>(PlayerController->PlayerCameraManager);
}
