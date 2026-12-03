#include "Animation/JY_AnimNotify_BlessingVfx.h"

#include "Blessing/JY_BlessingData.h"
#include "Blessing/JY_OwnedBlessingComponent.h"
#include "Animation/ActiveMontageInstanceScope.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_AnimNotify_BlessingVfx)

// [OwnClient] — 몽타주가 도는 곳마다 불리지만 데디 서버는 그리지 않는다
void UJY_AnimNotify_BlessingVfx::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) //override
{
	Super::Notify(MeshComp, Animation, EventReference);

	const UWorld* World = MeshComp->GetWorld();
	if (World->GetNetMode() == NM_DedicatedServer)
		return;

	/* 구르기·대시로 끊겨 빠지는 중에도 엔진은 노티파이를 낸다(AnimNotifyQueue.cpp:64) — 끊긴 자리 밖에서 터지지 않게 막는다 */
	if (IsMontageBlendingOut(MeshComp, EventReference) == true)
		return;

	UNiagaraSystem* Effect = FindEffect(MeshComp);
	if (Effect == nullptr)
		return;

	/* 엔진 AnimNotify_PlayNiagaraEffect와 같은 띄우기 (AnimNotify_PlayNiagaraEffect.cpp:112) */
	UNiagaraComponent* SpawnedEffect = nullptr;
	if (bAttached == true)
	{
		SpawnedEffect = UNiagaraFunctionLibrary::SpawnSystemAttached(Effect, MeshComp, SocketName, LocationOffset, RotationOffset, Scale, EAttachLocation::KeepRelativeOffset, true, ENCPoolMethod::None);
	}
	else
	{
		const FTransform SocketTransform = MeshComp->GetSocketTransform(SocketName);
		const FTransform OffsetTransform(RotationOffset, LocationOffset);
		const FTransform SpawnTransform = OffsetTransform * SocketTransform;
		const FVector SpawnLocation = SpawnTransform.GetLocation();
		const FRotator SpawnRotation = SpawnTransform.Rotator();
		SpawnedEffect = UNiagaraFunctionLibrary::SpawnSystemAtLocation(MeshComp, Effect, SpawnLocation, SpawnRotation, Scale, true, true, ENCPoolMethod::None);
	}

	/* 화면 밖 등으로 미리 걸러지면 만들어지지 않는다 (NiagaraFunctionLibrary.h bPreCullCheck) */
	if (SpawnedEffect == nullptr)
		return;

	SpawnedEffect->SetCustomTimeDilation(PlaySpeed);
}

FString UJY_AnimNotify_BlessingVfx::GetNotifyName_Implementation() const //override
{
	return FString::Printf(TEXT("BlessingVfx %s"), *EffectSlotTag.ToString());
}

bool UJY_AnimNotify_BlessingVfx::IsMontageBlendingOut(const USkeletalMeshComponent* MeshComp, const FAnimNotifyEventReference& EventReference)
{
	const UE::Anim::FAnimNotifyMontageInstanceContext* MontageContext = EventReference.GetContextData<UE::Anim::FAnimNotifyMontageInstanceContext>();
	UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
	if (MontageContext == nullptr || AnimInstance == nullptr)
		return false;

	/* 목표 가중치가 0이면 빠지는 중 (AnimMontage.h IsStopped) */
	const FAnimMontageInstance* MontageInstance = AnimInstance->GetMontageInstanceForID(MontageContext->MontageInstanceID);
	return MontageInstance != nullptr && MontageInstance->IsStopped() == true;
}

/* 몽타주 편집기 미리보기엔 축복 컴포넌트가 없어 기본 이펙트가 보인다 */
UNiagaraSystem* UJY_AnimNotify_BlessingVfx::FindEffect(const USkeletalMeshComponent* MeshComp) const
{
	const AActor* OwnerActor = MeshComp->GetOwner();
	if (OwnerActor == nullptr)
		return DefaultEffect;

	const UJY_OwnedBlessingComponent* OwnedBlessingComponent = OwnerActor->FindComponentByClass<UJY_OwnedBlessingComponent>();
	if (OwnedBlessingComponent == nullptr)
		return DefaultEffect;

	const FJY_BlessingEntry* ActionBlessing = OwnedBlessingComponent->FindActionBlessing(ActionTag);
	if (ActionBlessing == nullptr)
		return DefaultEffect;

	const TObjectPtr<UNiagaraSystem>* BlessingEffect = ActionBlessing->SwingEffects.Find(EffectSlotTag);
	if (BlessingEffect == nullptr)
		return DefaultEffect;

	return BlessingEffect->Get();
}
