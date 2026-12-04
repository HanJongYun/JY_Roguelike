#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/JY_GameplayAbility_Skill.h"
#include "JY_GameplayAbility_SkillMontage.generated.h"

class UAnimMontage;

/* 몽타주 하나 + 타격 이벤트 순서별 판정 모양 (회전베기 등). 커서 방향으로 시작 */
UCLASS(Abstract)
class UJY_GameplayAbility_SkillMontage : public UJY_GameplayAbility_Skill
{
	GENERATED_BODY()

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

protected:
	/* 이번 타격의 판정 모양. InOutOrigin = 아바타 위치·방향 (발도 돌진은 경로 상자로 바꿈) */
	virtual FJY_HitShape MakeHitShapeForEvent(int32 EventIndex, FTransform& InOutOrigin) const;

	/* [Server] [OwnClient] 방향이 정해지고 몽타주를 틀기 직전 */
	virtual void OnSkillStarted();

	/* [Server] [OwnClient] 타격 노티파이 (Event.Skill.Hit) — 기본은 이번 순서 모양 안 적을 한 번에 */
	virtual void OnSkillHit();

private:
	/* [Server] [OwnClient] 방향 도착 — 비용·몸 돌리기·몽타주 */
	UFUNCTION()
	void OnDirectionReceived(const FVector& Direction, FGameplayTag ApplicationTag);

	UFUNCTION()
	void OnHitEvent(FGameplayEventData Payload);

protected:
	/* 설정값 — GA_JY_Skill_* 의 Class Defaults */

	/* 스킬 몽타주 (루트모션, DefaultSlot). 노티파이: Event.Skill.Hit */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill")
	TObjectPtr<UAnimMontage> Montage;

	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill")
	float PlayRate = 1.0f;

	/* 루트모션 이동 거리 배율 (1.4 = 애니보다 40% 멀리) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill", Meta = (ClampMin = "0.1"))
	float RootMotionScale = 1.0f;

	/* 시작 섹션 (비우면 처음부터) — 애니 앞부분 준비 동작을 건너뛸 때 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill")
	FName StartSectionName;

	/* 타격 이벤트 순서대로 (모자라면 마지막 것 반복) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill")
	TArray<FJY_HitShape> HitShapes;

private:
	/* 이번 실행에서 몇 번째 타격인지 */
	int32 HitEventIndex = 0;
};
