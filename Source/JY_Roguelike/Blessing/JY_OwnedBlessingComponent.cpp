#include "Blessing/JY_OwnedBlessingComponent.h"
#include "Blessing/JY_BlessingDefinition.h"
#include "System/JY_LogChannels.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_OwnedBlessingComponent)

UJY_OwnedBlessingComponent::UJY_OwnedBlessingComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	/* 얻을 때와 타격 때만 동작 */
	PrimaryComponentTick.bCanEverTick = false;
}

// [Server]
void UJY_OwnedBlessingComponent::AddBlessing(const UJY_BlessingDefinition* Blessing)
{
	const int32 MaxLevel = Blessing->Levels.Num();
	if (ensureMsgf(MaxLevel > 0, TEXT("%s: Levels가 비어 있음"), *Blessing->GetName()) == false)
		return;

	const int32 OwnedBlessingIndex = FindOwnedBlessingIndex(Blessing->ActionTag);
	if (OwnedBlessingIndex == INDEX_NONE)
	{
		FJY_OwnedBlessing NewOwnedBlessing;
		NewOwnedBlessing.Definition = Blessing;
		OwnedBlessings.Add(NewOwnedBlessing);

		UE_LOG(LogTemp, Warning, TEXT("[JY_QA][%s] AddBlessing 새로 추가: %s Lv1"), JY_GetNetRoleTag(GetOwner()), *Blessing->GetName());
		return;
	}

	FJY_OwnedBlessing& OwnedBlessing = OwnedBlessings[OwnedBlessingIndex];
	if (OwnedBlessing.Definition == Blessing)
	{
		OwnedBlessing.Level = FMath::Min(OwnedBlessing.Level + 1, MaxLevel);

		UE_LOG(LogTemp, Warning, TEXT("[JY_QA][%s] AddBlessing 레벨업: %s Lv%d (최대 %d)"), JY_GetNetRoleTag(GetOwner()), *Blessing->GetName(), OwnedBlessing.Level, MaxLevel);
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("[JY_QA][%s] AddBlessing 교체: %s Lv%d -> %s Lv1"), JY_GetNetRoleTag(GetOwner()), *OwnedBlessing.Definition->GetName(), OwnedBlessing.Level, *Blessing->GetName());

	/* 같은 행동의 다른 축복 — 1레벨부터 다시 */
	OwnedBlessing.Definition = Blessing;
	OwnedBlessing.Level = 1;
}

// [Server]
const UJY_BlessingDefinition* UJY_OwnedBlessingComponent::FindActionBlessing(const FGameplayTag& ActionTag) const
{
	const int32 OwnedBlessingIndex = FindOwnedBlessingIndex(ActionTag);
	if (OwnedBlessingIndex == INDEX_NONE)
		return nullptr;

	return OwnedBlessings[OwnedBlessingIndex].Definition;
}

// [Server]
int32 UJY_OwnedBlessingComponent::GetIncreaseRate(const FGameplayTag& ActionTag) const
{
	const int32 OwnedBlessingIndex = FindOwnedBlessingIndex(ActionTag);
	if (OwnedBlessingIndex == INDEX_NONE)
		return 0;

	const FJY_OwnedBlessing& OwnedBlessing = OwnedBlessings[OwnedBlessingIndex];
	const FJY_BlessingLevel& BlessingLevel = OwnedBlessing.Definition->Levels[OwnedBlessing.Level - 1];

	UE_LOG(LogTemp, Warning, TEXT("[JY_QA][%s] GetIncreaseRate: %s Lv%d -> %d"), JY_GetNetRoleTag(GetOwner()), *OwnedBlessing.Definition->GetName(), OwnedBlessing.Level, BlessingLevel.ActionIncreaseRate);

	return BlessingLevel.ActionIncreaseRate;
}

int32 UJY_OwnedBlessingComponent::FindOwnedBlessingIndex(const FGameplayTag& ActionTag) const
{
	auto IsSameAction = [&ActionTag](const FJY_OwnedBlessing& OwnedBlessing)
	{
		return OwnedBlessing.Definition->ActionTag == ActionTag;
	};

	return OwnedBlessings.IndexOfByPredicate(IsSameAction);
}
