#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "JY_AnimNotify_CameraEffect.generated.h"

class UCameraModifier;

/* 몽타주 순간에 내 카메라 연출 하나를 정한 시간 동안 켠다 (번쩍임 등) */
UCLASS(Const, HideCategories = Object, CollapseCategories, Meta = (DisplayName = "JY Camera Effect"))
class UJY_AnimNotify_CameraEffect : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;

protected:
	/* 설정값 — 몽타주 노티파이 디테일 패널 */

	/* 켤 카메라 연출 (UJY_CameraModifier_*) */
	UPROPERTY(EditAnywhere, Category = "JY")
	TSubclassOf<UCameraModifier> EffectClass;

	/* 켜 둘 시간 (실제 초) */
	UPROPERTY(EditAnywhere, Category = "JY", Meta = (ClampMin = "0.01"))
	float Seconds = 0.08f;
};
