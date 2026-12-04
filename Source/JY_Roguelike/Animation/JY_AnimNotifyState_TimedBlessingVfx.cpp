#include "Animation/JY_AnimNotifyState_TimedBlessingVfx.h"

#include "Blessing/JY_OwnedBlessingComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_AnimNotifyState_TimedBlessingVfx)

// [OwnClient] — 몽타주가 도는 곳마다 불리지만 데디 서버는 그리지 않는다
/* 엔진 TimedNiagaraEffect와 같은 방식 — 띄운 이펙트에 이 노티파이 이름표를 달아 끝날 때 찾는다 (AnimNotifyState_TimedNiagaraEffect.cpp:80) */
void UJY_AnimNotifyState_TimedBlessingVfx::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) //override
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	const UWorld* World = MeshComp->GetWorld();
	if (World->GetNetMode() == NM_DedicatedServer)
		return;

	/* 몽타주 편집기 미리보기엔 축복 컴포넌트가 없어 기본 이펙트가 보인다 */
	UNiagaraSystem* Effect = nullptr;
	if (UJY_OwnedBlessingComponent::FindActionEffect(MeshComp->GetOwner(), ActionTag, EffectSlotTag, OUT Effect) == false)
	{
		Effect = DefaultEffect;
	}
	if (Effect == nullptr)
		return;

	UNiagaraComponent* SpawnedEffect = UNiagaraFunctionLibrary::SpawnSystemAttached(Effect, MeshComp, SocketName, LocationOffset, RotationOffset, Scale, EAttachLocation::KeepRelativeOffset, true, ENCPoolMethod::None);

	/* 화면 밖 등으로 미리 걸러지면 만들어지지 않는다 (NiagaraFunctionLibrary.h bPreCullCheck) */
	if (SpawnedEffect == nullptr)
		return;

	SpawnedEffect->SetCustomTimeDilation(PlaySpeed);
	SpawnedEffect->ComponentTags.AddUnique(GetFName());
}

// [OwnClient]
/* 새로 그리기만 멈추고 이미 나온 궤적은 수명대로 흐려지게 둔다 — 다 사라지면 자동으로 지워진다 (AnimNotifyState_TimedNiagaraEffect.cpp:101) */
void UJY_AnimNotifyState_TimedBlessingVfx::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) //override
{
	TArray<USceneComponent*> Children;
	MeshComp->GetChildrenComponents(false, OUT Children);
	for (USceneComponent* Child : Children)
	{
		UNiagaraComponent* EffectComponent = Cast<UNiagaraComponent>(Child);
		if (EffectComponent == nullptr || EffectComponent->ComponentHasTag(GetFName()) == false)
			continue;

		EffectComponent->ComponentTags.Remove(GetFName());
		EffectComponent->Deactivate();
	}

	Super::NotifyEnd(MeshComp, Animation, EventReference);
}

FString UJY_AnimNotifyState_TimedBlessingVfx::GetNotifyName_Implementation() const //override
{
	return FString::Printf(TEXT("TimedBlessingVfx %s"), *EffectSlotTag.ToString());
}
