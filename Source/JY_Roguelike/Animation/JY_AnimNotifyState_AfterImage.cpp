#include "Animation/JY_AnimNotifyState_AfterImage.h"
#include "Animation/JY_AfterImageComponent.h"
#include "Components/SkeletalMeshComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_AnimNotifyState_AfterImage)

// [OwnClient] [SimulatedProxy] 화면이 없는 데디 서버는 건너뛴다
void UJY_AnimNotifyState_AfterImage::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) //override
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (MeshComp->GetWorld()->GetNetMode() == NM_DedicatedServer || Material == nullptr)
		return;

	/* 애니 편집기 미리보기 메시는 주인에게 잔상 컴포넌트가 없다 */
	UJY_AfterImageComponent* AfterImageComponent = MeshComp->GetOwner()->FindComponentByClass<UJY_AfterImageComponent>();
	if (AfterImageComponent == nullptr)
		return;

	AfterImageComponent->StartAfterImage(Material, Interval, Lifetime);
}

// [OwnClient] [SimulatedProxy]
void UJY_AnimNotifyState_AfterImage::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) //override
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	UJY_AfterImageComponent* AfterImageComponent = MeshComp->GetOwner()->FindComponentByClass<UJY_AfterImageComponent>();
	if (AfterImageComponent == nullptr)
		return;

	AfterImageComponent->StopAfterImage();
}
