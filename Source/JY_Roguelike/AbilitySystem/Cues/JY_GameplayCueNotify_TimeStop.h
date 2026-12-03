#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Static.h"
#include "JY_GameplayCueNotify_TimeStop.generated.h"

/* 시간 멈춤 동안 — 화면 회색 + Mass 적 모션 느리게. 적 시간 배율은 큐 크기(RawMagnitude). 태그는 GCN_JY_TimeStop BP에서 */
UCLASS(Abstract)
class UJY_GameplayCueNotify_TimeStop : public UGameplayCueNotify_Static
{
	GENERATED_BODY()

public:
	virtual bool OnActive_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;
	virtual bool OnRemove_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;

private:
	/* 대상(플레이어)의 카메라 채도 덮어쓰기 — bGray가 거짓이면 원래대로 */
	void SetScreenGray(AActor* MyTarget, bool bGray) const;

protected:
	/* 설정값 — GCN_JY_TimeStop */

	/* 멈춘 동안 화면 채도 (0 = 완전 회색) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|TimeStop", Meta = (ClampMin = "0", ClampMax = "1"))
	float ScreenSaturation = 0.1f;
};
