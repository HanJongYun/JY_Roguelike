#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "GameplayTagContainer.h"
#include "JY_AnimNotify_BlessingVfx.generated.h"

class UAnimSequenceBase;
class UNiagaraSystem;

/* 휘두를 때 이펙트 — 그 행동에 축복이 있으면 축복 표의 이펙트, 없으면 기본 이펙트 */
UCLASS(Const, HideCategories = Object, CollapseCategories, Meta = (DisplayName = "JY Blessing Vfx"))
class UJY_AnimNotify_BlessingVfx : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;

private:
	/* 가진 축복이 이 행동·자리에 정한 이펙트. 없으면 기본 */
	UNiagaraSystem* FindEffect(const USkeletalMeshComponent* MeshComp) const;

	/* 이 노티파이를 낸 몽타주가 끊겨 빠지는 중인지 (몽타주가 아니면 false) */
	static bool IsMontageBlendingOut(const USkeletalMeshComponent* MeshComp, const FAnimNotifyEventReference& EventReference);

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

	/* 켜면 소켓을 따라 움직임 (칼 궤적·칼날 불), 끄면 생긴 자리에 남음 (칼기·충격파·폭발) — 남는 쪽이 대부분이라 기본은 끔 */
	UPROPERTY(EditAnywhere, Category = "JY")
	bool bAttached = false;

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
