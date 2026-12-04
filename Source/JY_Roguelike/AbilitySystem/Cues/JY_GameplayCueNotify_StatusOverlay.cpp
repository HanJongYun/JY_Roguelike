#include "AbilitySystem/Cues/JY_GameplayCueNotify_StatusOverlay.h"
#include "Combat/JY_HitReactionComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_GameplayCueNotify_StatusOverlay)

// [OwnClient] [SimulatedProxy]
/* OnActive 대신 WhileActive — 늦게 보이게 된 캐릭터(이미 독 상태)에도 불린다 (GameplayCueNotify_Looping.cpp:70) */
bool AJY_GameplayCueNotify_StatusOverlay::WhileActive_Implementation(AActor* Target, const FGameplayCueParameters& Parameters) //override
{
	const bool bResult = Super::WhileActive_Implementation(Target, Parameters);

	UJY_HitReactionComponent* HitReaction = Target != nullptr ? Target->FindComponentByClass<UJY_HitReactionComponent>() : nullptr;
	if (HitReaction != nullptr)
	{
		HitReaction->SetBodyStatusColor(StatusColor);
	}
	return bResult;
}

// [OwnClient] [SimulatedProxy]
bool AJY_GameplayCueNotify_StatusOverlay::OnRemove_Implementation(AActor* Target, const FGameplayCueParameters& Parameters) //override
{
	const bool bResult = Super::OnRemove_Implementation(Target, Parameters);

	UJY_HitReactionComponent* HitReaction = Target != nullptr ? Target->FindComponentByClass<UJY_HitReactionComponent>() : nullptr;
	if (HitReaction != nullptr)
	{
		HitReaction->SetBodyStatusColor(FLinearColor::Transparent);
	}
	return bResult;
}
