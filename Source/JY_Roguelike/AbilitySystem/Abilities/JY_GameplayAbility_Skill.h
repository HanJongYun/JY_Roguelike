#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/JY_GameplayAbility_Attack.h"
#include "Combat/JY_CombatTypes.h"
#include "JY_GameplayAbility_Skill.generated.h"

class UAnimMontage;
struct FJY_SkillEntry;

/* 스킬 GA 공통 — 쿨타임, 스킬 데이터 칸, 끊기 구간, 몽타주 하나 + 타격 순서별 판정 모양으로 커서 방향에 시작 */
UCLASS(Abstract)
class UJY_GameplayAbility_Skill : public UJY_GameplayAbility_Attack
{
	GENERATED_BODY()

public:
	UJY_GameplayAbility_Skill(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

public:
	virtual const FGameplayTagContainer* GetCooldownTags() const override;
	virtual void ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;
	virtual void InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual bool IsBlockingOtherAttacks() const override;

protected:
	/* [Server] [OwnClient] 스펙에 붙은 스킬 태그로 DA_JY_SkillData의 칸 찾기. 없으면 nullptr */
	const FJY_SkillEntry* FindSkillEntry(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo) const;

	/* [Server] [OwnClient] 지금 실행 중인 스킬의 칸 */
	const FJY_SkillEntry& GetCurrentSkillEntry() const;

	/* 판정 모양에 범위 배율 (반지름·폭만 — 상자 길이는 그대로) */
	static FJY_HitShape ScaleHitShape(const FJY_HitShape& Shape, float RadiusScale);

	/* [OwnClient] 이동 입력 대기 시작 — 끊기 구간 안에서 들어오면 스킬을 끝냄 */
	void StartMoveCancelListener();

	/* [Server] [OwnClient] 이 스킬이 튼 몽타주의 재생 위치가 끊기 구간(JY Cancel Window) 안인지 */
	bool IsInCancelWindow() const;

	/* [Server] [OwnClient] 비용(쿨타임)을 내기 전 검사 — 못 하면 시작하지 않음. ApplicationTag = 시작 태그(공중 여부) */
	virtual bool CanStartSkill(const FGameplayTag& ApplicationTag);

	/* [Server] [OwnClient] 이번 실행의 몽타주 재생 속도 */
	virtual float ComputeMontagePlayRate(const FVector& Direction) const;

	/* [Server] [OwnClient] 방향이 정해지고 몽타주를 틀기 직전 */
	virtual void OnSkillStarted(const FVector& Direction);

	/* 이번 타격의 판정 모양. InOutOrigin = 아바타 위치·방향 (발도 돌진은 경로 상자로 바꿈) */
	virtual FJY_HitShape MakeHitShapeForEvent(int32 EventIndex, FTransform& InOutOrigin) const;

	/* [Server] [OwnClient] 타격 노티파이 (Event.Skill.Hit) — 기본은 이번 순서 모양 안 적을 한 번에 */
	virtual void OnSkillHit();

private:
	/* [Server] [OwnClient] 방향 도착 — 검사·비용·몸 돌리기·몽타주 */
	UFUNCTION()
	void OnDirectionReceived(const FVector& Direction, FGameplayTag ApplicationTag);

	UFUNCTION()
	void OnHitEvent(FGameplayEventData Payload);

	UFUNCTION()
	void OnMoveInput();

protected:
	/* 설정값 — GA_JY_Skill_* 의 Class Defaults */

	/* 스킬 몽타주 (루트모션, DefaultSlot). 노티파이: Event.Skill.Hit */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill")
	TObjectPtr<UAnimMontage> Montage;

	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill", Meta = (ClampMin = "0.1"))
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
