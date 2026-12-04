#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "JY_AnimNotifyState_AfterImage.generated.h"

class UMaterialInterface;

/* 노티파이 구간 동안 잔상을 남긴다 (캐릭터의 UJY_AfterImageComponent) */
UCLASS(Const, HideCategories = Object, CollapseCategories, Meta = (DisplayName = "JY After Image"))
class UJY_AnimNotifyState_AfterImage : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

protected:
	/* 설정값 — 몽타주 노티파이 디테일 패널 */

	/* 잔상 재질 (반투명, M_JY_AfterImage) */
	UPROPERTY(EditAnywhere, Category = "JY")
	TObjectPtr<UMaterialInterface> Material;

	/* 잔상을 남기는 간격 (초) */
	UPROPERTY(EditAnywhere, Category = "JY", Meta = (ClampMin = "0.01"))
	float Interval = 0.04f;

	/* 잔상 하나가 보이는 시간 (초) */
	UPROPERTY(EditAnywhere, Category = "JY", Meta = (ClampMin = "0.01"))
	float Lifetime = 0.25f;
};
