#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Static.h"
#include "JY_GameplayCueNotify_BlessingVfx.generated.h"

class UNiagaraSystem;

/* 한 번 터지는 이펙트 — 큐 대상(내 캐릭터)의 행동 축복에 이펙트 자리가 있으면 그것, 없으면 기본 이펙트. 태그·칸은 GCN_JY_* BP에서 */
UCLASS(Abstract)
class UJY_GameplayCueNotify_BlessingVfx : public UGameplayCueNotify_Static
{
	GENERATED_BODY()

public:
	virtual bool OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;

protected:
	/* 설정값 — GCN_JY_IaiMark 등 */

	/* 축복을 찾을 행동 (Skill.IaiDash 등) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|BlessingVfx", Meta = (Categories = "Skill"))
	FGameplayTag ActionTag;

	/* 축복 표 SwingEffects에서 찾을 이펙트 자리 (Vfx.Slot.TargetSlash 등) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|BlessingVfx", Meta = (Categories = "Vfx.Slot"))
	FGameplayTag EffectSlotTag;

	/* 축복이 없을 때 이펙트 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|BlessingVfx")
	TObjectPtr<UNiagaraSystem> DefaultEffect;
};
