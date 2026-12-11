#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/JY_GameplayAbility.h"
#include "JY_GameplayAbility_Attack.generated.h"

class UCameraShakeBase;
class UJY_AbilityTask_WaitDirection;
class AJY_Object;
struct FJY_BlessingEntry;
struct FJY_CombatTarget;
struct FJY_HitShape;

/* 공격 어빌리티 공통 — 대시 중이나 다른 공격을 끊을 수 없는 동안엔 시작하지 않음, 타격 원점, 맞힘 처리 */
UCLASS(Abstract)
class UJY_GameplayAbility_Attack : public UJY_GameplayAbility
{
	GENERATED_BODY()

public:
	UJY_GameplayAbility_Attack(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

public:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

protected:
	/* [Server] [OwnClient] 실행 중인 이 공격이 지금 다른 공격의 시작을 막는지 */
	virtual bool IsBlockingOtherAttacks() const;

	/* [OwnClient] 공중이면 Ability.Start.Air, 땅이면 빈 태그 — 첫 방향과 함께 서버로 보냄 */
	FGameplayTag MakeStartTag() const;

	/* [OwnClient] 시작 방향 보내기 — 커서 방향 + 시작 태그(공중 여부)를 발동 예측 키로 */
	void SendStartDirection(UJY_AbilityTask_WaitDirection* DirectionTask, const FGameplayAbilityActivationInfo& ActivationInfo) const;

	/* 아바타 위치 + 수평 방향 */
	FTransform GetAvatarHitOrigin() const;

	/* [Server] [OwnClient] 모양 안 적 판정 — 서버는 피해·밀기·피격 연출, 조종 클라는 맞으면 화면만 흔듦. ActionMultiplier = 행동 배율(만분율), ActionTag = 행동(Skill.*), KnockbackForce·KnockbackLiftForce = Mass 적을 밀고 띄우는 힘, StatusGaugeScale = 게이지형 상태이상(빙결)이 차는 양 배율 */
	void ApplyHitInShape(const FJY_HitShape& Shape, const FTransform& Origin, int32 ActionMultiplier, const FGameplayTag& ActionTag, float KnockbackSpeed, float KnockbackForce, float KnockbackLiftForce, float StatusGaugeScale, FGameplayTag HitCueTag, TSubclassOf<UCameraShakeBase> HitCameraShake, const FVector& ObjectPushDirection = FVector::ZeroVector) const;

	/* [Server] [OwnClient] 이미 정한 적들에게 타격 — ApplyHitInShape에서 찾기만 뺀 것 (발도는 미리 확정한 적을 하나씩). OriginLocation = 밀기 방향 기준 */
	void ApplyHitToTargets(TConstArrayView<FJY_CombatTarget> Targets, const FVector& OriginLocation, int32 ActionMultiplier, const FGameplayTag& ActionTag, float KnockbackSpeed, float KnockbackForce, float KnockbackLiftForce, float StatusGaugeScale, FGameplayTag HitCueTag, TSubclassOf<UCameraShakeBase> HitCameraShake, const FVector& ObjectPushDirection = FVector::ZeroVector) const;

	/* [Server] 맞힘 자리 아래 바닥에 스킬 줄 물체 + 이 행동 축복이 더하는 물체를 놓고 발동 */
	void SpawnHitActors(const TArray<TSubclassOf<AJY_Object>>& ActorClasses, const FGameplayTag& ActionTag, const FVector& Location) const;

	/* [Server] [OwnClient] 이 행동에 붙은 가진 축복. 없으면 nullptr */
	const FJY_BlessingEntry* FindActionBlessing(const FGameplayTag& ActionTag) const;

private:
	/* [Server] [OwnClient] 실행 중인 공격 중 다른 공격의 시작을 막는 것이 있는지 */
	static bool IsBlockingAttackActive(const FGameplayAbilityActorInfo* ActorInfo);

	/* [OwnClient] 맞은 적마다 축복 맞힘 이펙트 */
	void SpawnBlessingHitEffects(const FJY_BlessingEntry& ActionBlessing, TConstArrayView<FJY_CombatTarget> Targets) const;

	/* [OwnClient] 축복의 맞힘 이벤트를 나에게 보냄 — 맞은 자리들을 실어 (번개 튕김 GA) */
	void SendBlessingHitEvent(const FJY_BlessingEntry& ActionBlessing, TConstArrayView<FJY_CombatTarget> Targets) const;

	/* [Server] 자리 아래 바닥에 물체들을 놓고 발동 — 축복의 속성·상태이상을 물체에 넘긴다 (ActionBlessing이 없으면 속성 없음) */
	void PlaceObjects(TConstArrayView<TSubclassOf<AJY_Object>> ActorClasses, const FJY_BlessingEntry* ActionBlessing, const FVector& Location) const;
};
