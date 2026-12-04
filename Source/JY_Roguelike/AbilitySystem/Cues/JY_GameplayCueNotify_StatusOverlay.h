#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Looping.h"
#include "JY_GameplayCueNotify_StatusOverlay.generated.h"

/* 상태이상 동안 몸 색을 바꾸고 이펙트를 붙여 둔다 (독) — 태그·이펙트·색은 GCN_JY_Status_* BP에서 */
UCLASS(Abstract)
class AJY_GameplayCueNotify_StatusOverlay : public AGameplayCueNotify_Looping
{
	GENERATED_BODY()

public:
	virtual bool WhileActive_Implementation(AActor* Target, const FGameplayCueParameters& Parameters) override;
	virtual bool OnRemove_Implementation(AActor* Target, const FGameplayCueParameters& Parameters) override;

protected:
	/* 설정값 — GCN_JY_Status_* 의 Class Defaults */

	/* 걸려 있는 동안 몸에 덮는 색 (알파 = 진하기) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|StatusOverlay")
	FLinearColor StatusColor = FLinearColor(0.0f, 1.0f, 0.0f, 0.4f);
};
