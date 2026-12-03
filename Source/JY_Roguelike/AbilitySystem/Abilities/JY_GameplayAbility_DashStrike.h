#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/JY_GameplayAbility_SkillMontage.h"
#include "JY_GameplayAbility_DashStrike.generated.h"

class UCameraShakeBase;
class UMaterialInterface;
class UNiagaraComponent;
class UNiagaraSystem;

/* 돌진 공격 (발도) — 루트모션으로 돌진하며 지나간 경로를 상자로 벤다. 돌진 끝 ~ 칼 넣는 순간 적 시간이 거의 멈춤 */
UCLASS(Abstract)
class UJY_GameplayAbility_DashStrike : public UJY_GameplayAbility_SkillMontage
{
	GENERATED_BODY()

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	virtual FJY_HitShape MakeHitShapeForEvent(int32 EventIndex, FTransform& InOutOrigin) const override;
	virtual void OnSkillStarted() override;

private:
	/* [Server] [OwnClient] 시간 멈춤 노티파이 (Event.Skill.TimeStop.Start) — 서버는 적 시간, 조종 클라는 연출 */
	UFUNCTION()
	void OnTimeStopStartEvent(FGameplayEventData Payload);

	/* [Server] [OwnClient] 칼 넣는 순간 노티파이 (Event.Skill.TimeStop.End) */
	UFUNCTION()
	void OnTimeStopEndEvent(FGameplayEventData Payload);

	/* [Server] 적 시간 되돌리기 — 끊겨 끝나도 부른다 */
	void StopTimeStop();

	/* [OwnClient] 멈춘 동안 연출 시작 — 베일 적 표시·카메라 다가가기 */
	void StartTimeStopPresentation();

	/* [OwnClient] 칼 넣는 순간 연출 — 번쩍임·흔들림·짧은 멈춤·적마다 베기 자국 */
	void PlayReleasePresentation();

	/* [OwnClient] 켜 둔 연출을 원래대로 — 끊겨 끝나도 부른다 */
	void StopPresentation();

	/* [OwnClient] 돌진 잔상 하나 — 지금 자세를 복사해 그 자리에 남긴다 */
	void SpawnAfterImage();

	/* [OwnClient] 카메라 거리 한 칸 갱신 (멈춘 동안 천천히 다가감) */
	void TickZoom();

protected:
	/* 설정값 — GA_JY_Skill_IaiDash 의 Class Defaults */

	/* 멈춘 동안 적 시간 배율 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|TimeStop", Meta = (ClampMin = "0.01", ClampMax = "1"))
	float TimeStopScale = 0.1f;

	/* 멈춘 동안 내 화면 연출 (GCN_JY_TimeStop) — 비우면 시간 멈춤 없음 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|TimeStop", Meta = (Categories = "GameplayCue"))
	FGameplayTag TimeStopCueTag;

	/* 연출 — 조종 클라 화면만. 하나씩 끄고 켜며 고른다 */

	/* ① 멈춘 동안 베일 적 표시 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation")
	bool bMarkTargets = true;

	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation", Meta = (EditCondition = "bMarkTargets"))
	TObjectPtr<UNiagaraSystem> MarkEffect;

	/* ② 칼 넣는 순간 흰 번쩍임 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation")
	bool bReleaseFlash = true;

	/* 번쩍임 밝기 (화면 색 배율) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation", Meta = (ClampMin = "1", EditCondition = "bReleaseFlash"))
	float FlashBrightness = 4.0f;

	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation", Meta = (ClampMin = "0.01", EditCondition = "bReleaseFlash"))
	float FlashSeconds = 0.08f;

	/* ② 칼 넣는 순간 화면 흔들림 (비우면 없음) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation")
	TSubclassOf<UCameraShakeBase> ReleaseCameraShake;

	/* ② 칼 넣는 순간 내 모션이 멈추는 시간 (초, 0이면 없음) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation", Meta = (ClampMin = "0"))
	float ReleaseHitStopSeconds = 0.1f;

	/* ③ 칼 넣는 순간 베일 적마다 늦게 터지는 베기 자국 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation")
	bool bSlashMarks = true;

	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation", Meta = (EditCondition = "bSlashMarks"))
	TObjectPtr<UNiagaraSystem> SlashMarkEffect;

	/* 적마다 자국이 터지는 간격 (초) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation", Meta = (ClampMin = "0", EditCondition = "bSlashMarks"))
	float SlashMarkInterval = 0.04f;

	/* ④ 돌진 중 잔상 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation")
	bool bAfterImage = true;

	/* 잔상 재질 (반투명) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation", Meta = (EditCondition = "bAfterImage"))
	TObjectPtr<UMaterialInterface> AfterImageMaterial;

	/* 잔상을 남기는 간격 (초) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation", Meta = (ClampMin = "0.01", EditCondition = "bAfterImage"))
	float AfterImageInterval = 0.04f;

	/* 잔상이 남아 있는 시간 (초) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation", Meta = (ClampMin = "0.01", EditCondition = "bAfterImage"))
	float AfterImageSeconds = 0.25f;

	/* ⑤ 멈춘 동안 카메라가 천천히 다가감 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation")
	bool bZoomIn = true;

	/* 다가간 끝 카메라 거리 배율 (0.7 = 70%) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation", Meta = (ClampMin = "0.1", ClampMax = "1", EditCondition = "bZoomIn"))
	float ZoomArmLengthScale = 0.75f;

	/* 끝까지 다가가는 시간 (초) — 멈춘 시간과 비슷하게 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill|Presentation", Meta = (ClampMin = "0.05", EditCondition = "bZoomIn"))
	float ZoomSeconds = 0.5f;

	/* 경로 상자 폭 (cm) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill", Meta = (ClampMin = "0"))
	float PathWidth = 200.0f;

	/* 도착한 몸 앞으로 상자를 더 뻗는 길이 (cm) — 칼이 닿는 거리 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill", Meta = (ClampMin = "0"))
	float FrontReach = 0.0f;

private:
	/* 돌진 시작 위치 */
	FVector StartLocation = FVector::ZeroVector;

	/* [Server] 지금 적 시간이 멈춰 있는지 */
	bool bTimeStopped = false;

	/* [OwnClient] 연출 상태 */

	/* 멈출 때 찾은 베일 적 자리 */
	TArray<FVector> MarkedLocations;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UNiagaraComponent>> MarkComponents;

	/* 다가가기 전 카메라 거리 (0이면 안 다가가는 중) */
	float ZoomStartArmLength = 0.0f;

	double ZoomStartSeconds = 0.0;

	FTimerHandle AfterImageTimerHandle;

	FTimerHandle ZoomTimerHandle;
};
