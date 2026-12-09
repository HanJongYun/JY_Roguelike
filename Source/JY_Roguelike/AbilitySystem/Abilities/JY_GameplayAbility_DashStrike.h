#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/JY_GameplayAbility_Skill.h"
#include "Combat/JY_CombatTypes.h"
#include "JY_GameplayAbility_DashStrike.generated.h"

/* 돌진 공격 (발도) — 루트모션으로 돌진하고, 지나간 경로 상자 안 적을 확정해 두었다가 칼 넣는 순간 하나씩 벤다. 연출은 몽타주 노티파이·큐 */
UCLASS(Abstract)
class UJY_GameplayAbility_DashStrike : public UJY_GameplayAbility_Skill
{
	GENERATED_BODY()

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	virtual FJY_HitShape MakeHitShapeForEvent(int32 EventIndex, FTransform& InOutOrigin) const override;
	virtual void OnSkillStarted(const FVector& Direction) override;
	virtual void OnSkillHit() override;

private:
	/* [Server] [OwnClient] 벨 적 확정 노티파이 (Event.Skill.TargetLock) — 조종 클라는 적마다 표시 */
	UFUNCTION()
	void OnTargetLockEvent(FGameplayEventData Payload);

	/* [Server] [OwnClient] 확정한 적 하나 베기 — 다 벴으면 타이머를 멈춘다 */
	void HitNextLockedTarget();

protected:
	/* 설정값 — GA_JY_Skill_IaiDash 의 Class Defaults */

	/* 확정한 적마다 띄우는 표시 (GCN_JY_IaiMark) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|IaiDash", Meta = (Categories = "GameplayCue"))
	FGameplayTag MarkCueTag;

	/* 적마다 베는 순간 자국 (GCN_JY_IaiSlash) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|IaiDash", Meta = (Categories = "GameplayCue"))
	FGameplayTag SlashCueTag;

	/* 적을 하나씩 베는 간격 (초) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|IaiDash", Meta = (ClampMin = "0.01"))
	float HitInterval = 0.04f;

	/* 경로 상자 폭 (cm) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|IaiDash", Meta = (ClampMin = "0"))
	float PathWidth = 200.0f;

	/* 도착한 몸 앞으로 상자를 더 뻗는 길이 (cm) — 칼이 닿는 거리 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|IaiDash", Meta = (ClampMin = "0"))
	float FrontReach = 0.0f;

private:
	/* 돌진 시작 위치 */
	FVector StartLocation = FVector::ZeroVector;

	/* 확정한 적 — 자리는 확정한 순간 그대로 (표시·자국 위치) */
	TArray<FJY_CombatTarget> LockedTargets;

	/* 다음에 벨 적 번호 */
	int32 NextTargetIndex = 0;

	FTimerHandle HitTimerHandle;
};
