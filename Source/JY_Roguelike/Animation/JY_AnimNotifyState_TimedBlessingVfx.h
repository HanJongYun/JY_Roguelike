#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "GameplayTagContainer.h"
#include "JY_AnimNotifyState_TimedBlessingVfx.generated.h"

class UAnimSequenceBase;
class UNiagaraSystem;

/* 노티파이 구간 동안만 소켓에 붙여 켜 두는 이펙트 (칼 궤적·칼날 불) — 축복이 있으면 축복 표의 이펙트, 없으면 기본 이펙트 */
UCLASS(Const, HideCategories = Object, CollapseCategories, Meta = (DisplayName = "JY Timed Blessing Vfx"))
class UJY_AnimNotifyState_TimedBlessingVfx : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;

protected:
	/* 설정값 — 몽타주 노티파이 디테일 패널 */

	/* 이 몽타주의 행동 (Skill.BasicAttack 등) — 축복 표 줄을 찾는 키 */
	UPROPERTY(EditAnywhere, Category = "JY", Meta = (Categories = "Skill"))
	FGameplayTag ActionTag;

	/* 이펙트 자리 — 축복 표 줄의 SwingEffects 키 */
	UPROPERTY(EditAnywhere, Category = "JY", Meta = (Categories = "Vfx.Slot"))
	FGameplayTag EffectSlotTag;

	/* 축복 없을 때 이펙트 (비우면 안 띄움) */
	UPROPERTY(EditAnywhere, Category = "JY")
	TObjectPtr<UNiagaraSystem> DefaultEffect;

	/* 붙일 소켓 (비우면 메시 원점) */
	UPROPERTY(EditAnywhere, Category = "JY", Meta = (AnimNotifyBoneName = "true"))
	FName SocketName;

	UPROPERTY(EditAnywhere, Category = "JY")
	FVector LocationOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "JY")
	FRotator RotationOffset = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, Category = "JY")
	FVector Scale = FVector::OneVector;

	/* 이펙트 재생 속도 — 2면 두 배 빨리 퍼지고 절반 시간에 사라진다 */
	UPROPERTY(EditAnywhere, Category = "JY", Meta = (ClampMin = "0.1"))
	float PlaySpeed = 1.0f;
};
