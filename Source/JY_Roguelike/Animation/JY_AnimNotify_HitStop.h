#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "JY_AnimNotify_HitStop.generated.h"

/* 맞힌 순간 내 몽타주를 잠깐 멈춤 (역경직) — 서버·클라가 같이 멈춰 루트모션 위치가 어긋나지 않는다 */
UCLASS(Const, HideCategories = Object, CollapseCategories, Meta = (DisplayName = "JY Hit Stop"))
class UJY_AnimNotify_HitStop : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;

protected:
	/* 설정값 — 몽타주 노티파이 디테일 패널 */

	/* 멈추는 시간 (내 몸 기준 초) */
	UPROPERTY(EditAnywhere, Category = "JY", Meta = (ClampMin = "0.01"))
	float Seconds = 0.1f;
};
