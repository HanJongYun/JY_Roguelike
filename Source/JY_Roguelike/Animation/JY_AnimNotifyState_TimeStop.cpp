#include "Animation/JY_AnimNotifyState_TimeStop.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "GameplayCueManager.h"
#include "Kismet/GameplayStatics.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_AnimNotifyState_TimeStop)

// [Server] [OwnClient]
void UJY_AnimNotifyState_TimeStop::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) //override
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	SetTimeStop(MeshComp, true);
}

// [Server] [OwnClient]
/* 몽타주가 중간에 끊겨도 엔진이 활성 구간에 종료를 보낸다(AnimInstance.cpp:1951) → 시간이 멈춘 채 남지 않음 */
void UJY_AnimNotifyState_TimeStop::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) //override
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	SetTimeStop(MeshComp, false);
}

// [Server] [OwnClient]
/*
 * 전체 시간은 서버가 바꾸면 복제되지만(WorldSettings.cpp:393) 조종 클라도 바로 바꿔 지연 없이 멈춘다.
 * 주인 시간 = 1/배율이라 내 몸은 그대로 — 이동은 SavedMove가 주인 배율을 실어 서버와 맞는다(CharacterMovementComponent.cpp:12821).
 * 주인 시간은 복제되지 않아(Actor.h:797) 서버·조종 클라가 각자 바꾼다
 */
void UJY_AnimNotifyState_TimeStop::SetTimeStop(USkeletalMeshComponent* MeshComp, bool bStop) const
{
	/* 애니 편집기 미리보기는 주인이 폰이 아니다 */
	APawn* OwnerPawn = Cast<APawn>(MeshComp->GetOwner());
	if (OwnerPawn == nullptr)
		return;

	const bool bLocallyControlled = OwnerPawn->IsLocallyControlled();
	if (OwnerPawn->HasAuthority() == false && bLocallyControlled == false)
		return;

	const float GlobalTimeScale = bStop == true ? TimeScale : 1.0f;
	UGameplayStatics::SetGlobalTimeDilation(OwnerPawn, GlobalTimeScale);
	OwnerPawn->CustomTimeDilation = 1.0f / GlobalTimeScale;

	if (bLocallyControlled == false || CueTag.IsValid() == false)
		return;

	/* 내 화면 연출이라 복제할 필요가 없다 — 서버 큐를 기다리면 왕복 지연만큼 늦게 회색이 된다 */
	const FGameplayCueParameters CueParameters;
	if (bStop == true)
	{
		UGameplayCueManager::AddGameplayCue_NonReplicated(OwnerPawn, CueTag, CueParameters);
	}
	else
	{
		UGameplayCueManager::RemoveGameplayCue_NonReplicated(OwnerPawn, CueTag, CueParameters);
	}
}

FString UJY_AnimNotifyState_TimeStop::GetNotifyName_Implementation() const //override
{
	return FString::Printf(TEXT("Time Stop x%.2f"), TimeScale);
}
