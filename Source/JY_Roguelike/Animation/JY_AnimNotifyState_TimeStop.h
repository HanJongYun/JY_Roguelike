#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "GameplayTagContainer.h"
#include "JY_AnimNotifyState_TimeStop.generated.h"

/* 노티파이 구간 동안 시간 멈춤 — 나만 빼고 전부 느려지고, 내 화면에 시간 멈춤 큐를 붙인다 */
UCLASS(Const, HideCategories = Object, CollapseCategories, Meta = (DisplayName = "JY Time Stop"))
class UJY_AnimNotifyState_TimeStop : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;

private:
	/* 전체 시간과 주인 시간을 함께 바꾼다 — bStop이 거짓이면 원래대로 */
	void SetTimeStop(USkeletalMeshComponent* MeshComp, bool bStop) const;

protected:
	/* 설정값 — 몽타주 노티파이 디테일 패널 */

	/* 멈춘 동안 전체 시간 배율 (0.1 = 10배 느리게) */
	UPROPERTY(EditAnywhere, Category = "JY", Meta = (ClampMin = "0.01", ClampMax = "1"))
	float TimeScale = 0.1f;

	/* 멈춘 동안 내 화면 연출 (GCN_JY_TimeStop, 비우면 없음) */
	UPROPERTY(EditAnywhere, Category = "JY", Meta = (Categories = "GameplayCue"))
	FGameplayTag CueTag;
};
