#include "Animation/JY_AnimNotify_CameraEffect.h"
#include "Camera/JY_PlayerCameraManager.h"
#include "Camera/CameraModifier.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_AnimNotify_CameraEffect)

// [OwnClient] 서버·남의 화면에서는 아무 일도 없다
void UJY_AnimNotify_CameraEffect::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) //override
{
	Super::Notify(MeshComp, Animation, EventReference);

	const APawn* OwnerPawn = Cast<APawn>(MeshComp->GetOwner());
	if (OwnerPawn == nullptr || OwnerPawn->IsLocallyControlled() == false)
		return;

	const APlayerController* PlayerController = Cast<APlayerController>(OwnerPawn->GetController());
	if (PlayerController == nullptr)
		return;

	AJY_PlayerCameraManager* CameraManager = Cast<AJY_PlayerCameraManager>(PlayerController->PlayerCameraManager);
	if (CameraManager == nullptr)
		return;

	CameraManager->AddCameraEffect(EffectClass, Seconds);
}

FString UJY_AnimNotify_CameraEffect::GetNotifyName_Implementation() const //override
{
	if (EffectClass == nullptr)
		return Super::GetNotifyName_Implementation();

	return EffectClass->GetName();
}
