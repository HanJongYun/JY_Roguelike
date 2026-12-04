#include "Animation/JY_AnimNotify_HitStop.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_AnimNotify_HitStop)

// [Server] [OwnClient] [SimulatedProxy]
/* 몽타주 재생 속도만 0 — 루트모션 이동도 같이 멈추고, 서버·클라 모두 이 노티파이를 받아 같은 길이만큼 멈춘다 */
void UJY_AnimNotify_HitStop::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) //override
{
	Super::Notify(MeshComp, Animation, EventReference);

	UAnimMontage* Montage = Cast<UAnimMontage>(Animation);
	UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
	const AActor* OwnerActor = MeshComp->GetOwner();
	if (Montage == nullptr || AnimInstance == nullptr || OwnerActor == nullptr)
		return;

	const float PlayRate = AnimInstance->Montage_GetPlayRate(Montage);
	AnimInstance->Montage_SetPlayRate(Montage, 0.0f);

	auto EndHitStop = [AnimInstance, Montage, PlayRate]()
	{
		AnimInstance->Montage_SetPlayRate(Montage, PlayRate);
	};
	const FTimerDelegate EndHitStopDelegate = FTimerDelegate::CreateWeakLambda(AnimInstance, EndHitStop);

	/* 월드 타이머는 전체 시간을 따른다 — 주인 시간 배율로 나눠 내 몸 기준 초로 맞춘다 */
	const float TimerSeconds = Seconds / OwnerActor->CustomTimeDilation;
	FTimerHandle HitStopTimerHandle;
	MeshComp->GetWorld()->GetTimerManager().SetTimer(HitStopTimerHandle, EndHitStopDelegate, TimerSeconds, false);
}

FString UJY_AnimNotify_HitStop::GetNotifyName_Implementation() const //override
{
	return FString::Printf(TEXT("Hit Stop %.2fs"), Seconds);
}
