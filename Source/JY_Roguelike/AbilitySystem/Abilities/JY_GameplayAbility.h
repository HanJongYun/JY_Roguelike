#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "JY_GameplayAbility.generated.h"

class UJY_AbilitySystemComponent;
class UAnimMontage;
class UCameraShakeBase;
class AJY_Object;
struct FJY_BlessingEntry;
struct FJY_CombatTarget;
struct FJY_HitShape;

/* 어빌리티가 입력에 어떻게 반응해 발동하는지 */
UENUM(BlueprintType)
enum class EJY_AbilityActivationPolicy : uint8
{
	/* 누른 순간 한 번 */
	OnInputTriggered,

	/* 누르고 있는 동안, 끝나면 다시 */
	WhileInputActive
};

/* 프로젝트 어빌리티 공용 부모 */
UCLASS(Abstract)
class UJY_GameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UJY_GameplayAbility(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

public:
	EJY_AbilityActivationPolicy GetActivationPolicy() const { return ActivationPolicy; }

	/* 이 어빌리티를 가진 ASC (프로젝트 ASC 타입) */
	UJY_AbilitySystemComponent* GetJYAbilitySystemComponentFromActorInfo() const;

protected:
	/* [OwnClient] 커서가 가리키는 수평 방향 (커서 광선 ∩ 발 높이 평면). 실패하면 몸 앞 */
	FVector ComputeCursorDirection() const;

	/* [Server] [OwnClient] 몸을 수평 방향으로 돌리기 */
	void FaceDirection(const FVector& Direction) const;

	/* [Server] [OwnClient] 모양 안 적 판정 — 서버는 피해·밀기·피격 연출, 조종 클라는 맞으면 화면만 흔듦. ActionMultiplier = 행동 배율(만분율), ActionTag = 행동(Skill.*), KnockbackForce·KnockbackLiftForce = Mass 적을 밀고 띄우는 힘 */
	void ApplyHitInShape(const FJY_HitShape& Shape, const FTransform& Origin, int32 ActionMultiplier, const FGameplayTag& ActionTag, float KnockbackSpeed, float KnockbackForce, float KnockbackLiftForce, FGameplayTag HitCueTag, TSubclassOf<UCameraShakeBase> HitCameraShake, const FVector& ObjectPushDirection = FVector::ZeroVector) const;

	/* [Server] [OwnClient] 이미 정한 적들에게 타격 — ApplyHitInShape에서 찾기만 뺀 것 (발도는 미리 확정한 적을 하나씩). OriginLocation = 밀기 방향 기준 */
	void ApplyHitToTargets(TConstArrayView<FJY_CombatTarget> Targets, const FVector& OriginLocation, int32 ActionMultiplier, const FGameplayTag& ActionTag, float KnockbackSpeed, float KnockbackForce, float KnockbackLiftForce, FGameplayTag HitCueTag, TSubclassOf<UCameraShakeBase> HitCameraShake, const FVector& ObjectPushDirection = FVector::ZeroVector) const;

	/* [Server] 맞힘 자리 아래 바닥에 스킬 줄 물체 + 이 행동 축복이 더하는 물체를 놓고 발동 */
	void SpawnHitActors(const TArray<TSubclassOf<AJY_Object>>& ActorClasses, const FGameplayTag& ActionTag, const FVector& Location) const;

	/* [Server] [OwnClient] 몽타주 재생 — 끝나면 어빌리티 정상 종료, 끊기면 취소 종료 */
	void PlayMontageUntilEnd(UAnimMontage* MontageToPlay, float MontagePlayRate, FName StartSection = NAME_None, float RootMotionScale = 1.0f);

	/* [Server] [OwnClient] 이 행동에 붙은 가진 축복. 없으면 nullptr */
	const FJY_BlessingEntry* FindActionBlessing(const FGameplayTag& ActionTag) const;

private:

	/* [OwnClient] 맞은 적마다 축복 맞힘 이펙트 */
	void SpawnBlessingHitEffects(const FJY_BlessingEntry& ActionBlessing, TConstArrayView<FJY_CombatTarget> Targets) const;

	/* [OwnClient] 축복의 맞힘 이벤트를 나에게 보냄 — 맞은 자리들을 실어 (번개 튕김 GA) */
	void SendBlessingHitEvent(const FJY_BlessingEntry& ActionBlessing, TConstArrayView<FJY_CombatTarget> Targets) const;

	/* [Server] 자리 아래 바닥에 물체들을 놓고 발동 — 축복의 속성·상태이상을 물체에 넘긴다 (ActionBlessing이 없으면 속성 없음) */
	void PlaceObjects(TConstArrayView<TSubclassOf<AJY_Object>> ActorClasses, const FJY_BlessingEntry* ActionBlessing, const FVector& Location) const;

	UFUNCTION()
	void OnMontageEnded();

	UFUNCTION()
	void OnMontageCancelled();

protected:
	/* 설정값 — 각 어빌리티 생성자 또는 GA_ 블루프린트에서 */

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "JY|Ability Activation")
	EJY_AbilityActivationPolicy ActivationPolicy = EJY_AbilityActivationPolicy::OnInputTriggered;
};
