#include "AbilitySystem/Abilities/JY_GameplayAbility_ChainLightning.h"
#include "Combat/JY_CombatQuerySubsystem.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_GameplayAbility_ChainLightning)

namespace JY_ChainLightning
{
	/* 이보다 가까우면 처음 맞은 적 자신으로 본다 (cm) */
	static constexpr float SourceExcludeDistance = 30.0f;
}

UJY_GameplayAbility_ChainLightning::UJY_GameplayAbility_ChainLightning(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	/*
	 * 조종 클라가 맞힐 때 예측 발동 → 이벤트 값(맞은 자리)이 서버로 간다. 서버는 피해, 클라는 번개를 직접 그린다.
	 * 큐로 번개마다 멀티캐스트하면 한 번에 2개 넘게 버려진다 (net.MaxRPCPerNetUpdate, GameplayCueManager.cpp:1045)
	 */
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

// [Server] [OwnClient]
/* 맞힐 때 공격 GA가 맞은 자리들을 실어 보낸다 (UJY_GameplayAbility::SendBlessingHitEvent) */
void UJY_GameplayAbility_ChainLightning::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) //override
{
	if (TriggerEventData != nullptr)
	{
		const FGameplayAbilityTargetDataHandle& TargetData = TriggerEventData->TargetData;
		for (int32 DataIndex = 0; DataIndex < TargetData.Num(); ++DataIndex)
		{
			const FGameplayAbilityTargetData* LocationData = TargetData.Get(DataIndex);
			const FTransform SourceTransform = LocationData->GetEndPointTransform();
			ChainFrom(SourceTransform.GetLocation());
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

// [Server] [OwnClient]
/* 클라도 Mass 적 위치를 복제받아 같은 적을 고른다 — 번개는 화면용이라 조금 어긋나도 된다 */
void UJY_GameplayAbility_ChainLightning::ChainFrom(const FVector& SourceLocation) const
{
	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	const UJY_CombatQuerySubsystem* CombatQuery = GetWorld()->GetSubsystem<UJY_CombatQuerySubsystem>();

	FJY_HitShape ChainShape;
	ChainShape.Type = EJY_HitShapeType::Sphere;
	ChainShape.Radius = ChainRadius;
	TArray<FJY_CombatTarget> Targets;
	CombatQuery->FindTargets(ChainShape, FTransform(SourceLocation), AvatarActor, OUT Targets);

	auto IsSourceTarget = [&SourceLocation](const FJY_CombatTarget& Target)
	{
		return FVector::Dist2D(Target.Location, SourceLocation) < JY_ChainLightning::SourceExcludeDistance;
	};
	Targets.RemoveAll(IsSourceTarget);

	auto IsCloser = [&SourceLocation](const FJY_CombatTarget& Left, const FJY_CombatTarget& Right)
	{
		return FVector::DistSquared(Left.Location, SourceLocation) < FVector::DistSquared(Right.Location, SourceLocation);
	};
	Targets.Sort(IsCloser);

	const bool bServer = CurrentActorInfo->IsNetAuthority();
	const bool bLocal = CurrentActorInfo->IsLocallyControlled();
	const int32 HitTargetCount = FMath::Min(ChainCount, Targets.Num());
	for (int32 TargetIndex = 0; TargetIndex < HitTargetCount; ++TargetIndex)
	{
		const FJY_CombatTarget& Target = Targets[TargetIndex];

		if (bServer == true)
		{
			FJY_HitPayload HitPayload;
			HitPayload.DamageType = EJY_DamageType::Strike;
			HitPayload.ActionMultiplier = ActionMultiplier;
			HitPayload.ElementTag = ElementTag;
			HitPayload.HitCueTag = HitCueTag;
			HitPayload.Instigator = AvatarActor;
			CombatQuery->ApplyHit(Target, HitPayload);
		}

		if (bLocal == false || BeamEffect == nullptr)
			continue;

		UNiagaraComponent* BeamComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(AvatarActor, BeamEffect, SourceLocation);
		if (BeamComponent == nullptr)
			continue;

		BeamComponent->SetVariablePosition(BeamEndParameter, Target.Location);

		/* 끄면 남은 입자가 사라진 뒤 컴포넌트도 지워진다 (bAutoDestroy) */
		auto StopBeam = [BeamComponent]()
		{
			BeamComponent->Deactivate();
		};
		FTimerHandle BeamTimerHandle;
		const FTimerDelegate StopBeamDelegate = FTimerDelegate::CreateWeakLambda(BeamComponent, StopBeam);
		GetWorld()->GetTimerManager().SetTimer(BeamTimerHandle, StopBeamDelegate, BeamSeconds, false);
	}
}
