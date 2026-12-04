#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/JY_GameplayAbility_Skill.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "JY_GameplayAbility_ArrowRain.generated.h"

class AJY_CursorTargetActor;
class AGameplayAbilityWorldReticle;
class UAnimMontage;
class UNiagaraSystem;
class UNiagaraComponent;

/* 화살비 한 속성의 모습 — 떨어지는 것과 꽂힐 때 터짐 */
USTRUCT(BlueprintType)
struct FJY_RainLook
{
	GENERATED_BODY()

	/* 조준 원 색 (링 재질 Color) */
	UPROPERTY(EditDefaultsOnly)
	FLinearColor ReticleColor = FLinearColor::White;

	/* 하늘에서 떨어지는 이펙트 (화살·번개) */
	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<UNiagaraSystem> FallEffect;

	/* 땅에 닿을 때 터짐 */
	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<UNiagaraSystem> ImpactEffect;

	/* 떨어지는 시간 (초) — 0이면 날아오지 않고 그 자리에 바로 내리꽂힘 (번개) */
	UPROPERTY(EditDefaultsOnly, Meta = (ClampMin = "0"))
	float FallSeconds = 0.25f;

	/* 세로에서 기운 각도 — 쏜 쪽(플레이어 뒤)에서 날아오는 방향 */
	UPROPERTY(EditDefaultsOnly, Meta = (ClampMin = "0", ClampMax = "80"))
	float TiltDegrees = 30.0f;

	/* 꽂힌 채 그대로 있는 시간 (초) */
	UPROPERTY(EditDefaultsOnly, Meta = (ClampMin = "0"))
	float StuckSeconds = 0.5f;

	/* 꽂힌 뒤 투명해지며 사라지는 시간 (초) — 떨어지는 이펙트에 투명도 값(FadeParameterName)이 있어야 흐려진다 */
	UPROPERTY(EditDefaultsOnly, Meta = (ClampMin = "0"))
	float FadeSeconds = 0.3f;
};

/* 날아가는 화살 하나 — 쏘아 올리는 것과 떨어지는 것 (조종 클라 화면에만 있음) */
struct FJY_FallingArrow
{
	TWeakObjectPtr<UNiagaraComponent> Component;
	FVector StartLocation = FVector::ZeroVector;
	FVector LandLocation = FVector::ZeroVector;
	double LaunchSeconds = 0.0;
	bool bLanded = false;

	/* 띄울 때 정한 시간표 — 화살비가 끝나거나 다시 써도 이 화살은 자기 시간표대로 사라진다 */
	float MoveSeconds = 0.0f;
	float StuckSeconds = 0.0f;
	float FadeSeconds = 0.0f;

	/* 도착할 때 터짐 (쏘아 올리는 화살은 없음) */
	UNiagaraSystem* ImpactEffect = nullptr;
};

/* 화살비 — 키를 누르면 바닥 원 조준(제자리), 클릭하면 하늘로 쏘고 그 원에 여러 번 떨어짐. 쓰는 동안 칼 대신 활 */
UCLASS(Abstract)
class UJY_GameplayAbility_ArrowRain : public UJY_GameplayAbility_Skill
{
	GENERATED_BODY()

public:
	UJY_GameplayAbility_ArrowRain(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
	/* [Server] [OwnClient] 조준 시작 — 조종 클라만 원을 띄우고, 서버는 확정 지점을 기다림 */
	void StartAiming();

	/* [OwnClient] 조준하는 동안 매 프레임 몸을 커서 쪽으로 */
	void FaceCursorWhileAiming();

	/* [Server] [OwnClient] 칼·활 보이기 바꾸기 */
	void SetBowEquipped(bool bEquipped) const;

	/* [OwnClient] 판정 한 번에 맞춰 떨어질 화살들을 원 안 무작위 자리 위 하늘에 띄운다 */
	void LaunchRainArrows();

	/* [OwnClient] 활을 놓는 순간 손에서 하늘로 화살 하나 */
	void LaunchShotArrow();

	/* [OwnClient] 화살 이펙트를 띄우고 시작 → 도착으로 옮길 목록에 넣는다 */
	void StartMovingArrow(UNiagaraSystem* ArrowEffect, const FVector& StartLocation, const FVector& EndLocation, float MoveSeconds, float StuckSeconds, float FadeSeconds, UNiagaraSystem* ImpactEffect);

	/* [OwnClient] 날아가는 화살을 옮기고, 닿으면 터짐을 띄우고, 꽂힌 뒤 흐리게 지운다 */
	void MoveFallingArrows();

	/* [OwnClient] 몽타주의 엔진 Montage Notify — 이름이 ShotNotifyName이면 화살을 쏘아 올린다 */
	UFUNCTION()
	void OnMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload);


	/* [OwnClient] 이 스킬 축복 속성의 모습 — 없으면 기본 */
	const FJY_RainLook& FindRainLook() const;

	/* [Server] [OwnClient] 지점 판정 한 번 — 마지막엔 맞힘 물체를 놓음 */
	void ApplyRainHit();

	/* [Server] [OwnClient] 지점 확정 — 비용·몸 돌리기·발사 섹션·타격 예약 */
	UFUNCTION()
	void OnTargetConfirmed(const FGameplayAbilityTargetDataHandle& TargetData);

	UFUNCTION()
	void OnTargetCancelled(const FGameplayAbilityTargetDataHandle& TargetData);

protected:
	/* 설정값 — GA_JY_Skill_ArrowRain 의 Class Defaults */

	/* 섹션: 시작 → 조준(스스로 반복) → 발사 … → 끝 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain")
	TObjectPtr<UAnimMontage> Montage;

	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain", Meta = (ClampMin = "0.1"))
	float PlayRate = 1.0f;

	/* 클릭하면 넘어갈 발사 섹션 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain")
	FName FireSectionName = TEXT("Burst1");

	/* 조준 액터 (마우스 바닥 지점) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain")
	TSubclassOf<AJY_CursorTargetActor> TargetActorClass;

	/* 조준 원 — BP_JY_Reticle_ArrowRain */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain")
	TSubclassOf<AGameplayAbilityWorldReticle> ReticleClass;

	/* 몸에서 조준 지점까지 최대 (cm) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain", Meta = (ClampMin = "0"))
	float MaxRange = 800.0f;

	/* 떨어지는 범위 — 원(반지름 = 조준 원) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain")
	FJY_HitShape HitShape;

	/* 판정 중심 높이 — 바닥에서 몸 중심까지 (cm) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain", Meta = (ClampMin = "0"))
	float HitHeight = 90.0f;

	/* 클릭부터 첫 피해까지 (초) — 화살이 올라갔다 떨어지는 시간 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain", Meta = (ClampMin = "0"))
	float FirstHitDelay = 0.7f;

	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain", Meta = (ClampMin = "1"))
	int32 HitCount = 8;

	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain", Meta = (ClampMin = "0.01"))
	float HitInterval = 0.15f;

	/* 판정 한 번마다 떨어지는 화살 수 (보이기만 — 피해는 원 전체) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain|Look", Meta = (ClampMin = "1"))
	int32 ArrowsPerHit = 6;

	/* 떨어지는 이펙트의 투명도 값 이름 (NS_JY_RainArrow_* 의 User.FadeAlpha, 1 = 보임 · 0 = 사라짐) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain|Look")
	FName FadeParameterName = TEXT("User.FadeAlpha");

	/* 화살이 출발하는 높이 (cm) — 땅에서 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain|Look", Meta = (ClampMin = "0"))
	float FallHeight = 900.0f;

	/* 활을 놓는 순간 — 몽타주에 놓은 엔진 Montage Notify의 이름 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain|Look")
	FName ShotNotifyName = TEXT("Shot");

	/* 쏘아 올린 화살이 손에서 날아가는 거리 (cm) — 화면 위로 빠져나갈 만큼 (멈춘 자리에서 흐려진다) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain|Look", Meta = (ClampMin = "0"))
	float ShotRiseDistance = 3000.0f;

	/* 쏘아 올린 화살이 그 거리를 가는 시간 (초) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain|Look", Meta = (ClampMin = "0.01"))
	float ShotRiseSeconds = 0.5f;

	/* 축복 없을 때 모습 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain|Look")
	FJY_RainLook DefaultRainLook;

	/* 축복 속성 (Element.*) → 모습. 없는 속성은 기본 모습 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain|Look", Meta = (Categories = "Element"))
	TMap<FGameplayTag, FJY_RainLook> ElementRainLooks;

	/* 캐릭터 BP에서 이 태그(Component Tags)를 단 부품 — 활은 쓰는 동안만 보이고 칼은 숨김 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain")
	FName BowComponentTag = TEXT("Bow");

	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain")
	FName SwordComponentTag = TEXT("Sword");

	/* 활을 붙일 캐릭터 메시 소켓 (왼손) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ArrowRain")
	FName BowSocketName = TEXT("hand_l");

private:
	/* 확정된 바닥 지점 */
	FVector TargetLocation = FVector::ZeroVector;

	int32 RemainingHits = 0;

	FTimerHandle HitTimerHandle;

	TArray<FJY_FallingArrow> FallingArrows;

	/* 이번 비에 쓰는 모습 (확정 때 정함) */
	const FJY_RainLook* ActiveRainLook = nullptr;

	int32 RemainingArrowLaunches = 0;

	FTimerHandle ArrowLaunchTimerHandle;

	FTimerHandle ArrowMoveTimerHandle;

	FTimerHandle AimFaceTimerHandle;
};
