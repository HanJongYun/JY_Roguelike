#include "Blessing/JY_OwnedBlessingComponent.h"
#include "Blessing/JY_BlessingData.h"
#include "Blessing/JY_DuoBlessingData.h"
#include "Blessing/JY_PassiveBlessingData.h"
#include "System/JY_AssetManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_OwnedBlessingComponent)

UJY_OwnedBlessingComponent::UJY_OwnedBlessingComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	/* 얻을 때와 타격 때만 동작 */
	PrimaryComponentTick.bCanEverTick = false;
}

// [Server]
void UJY_OwnedBlessingComponent::AddBlessing(const FGameplayTag& ElementTag, const FGameplayTag& ActionTag)
{
	const UJY_BlessingData* BlessingData = UJY_AssetManager::Get().GetBlessingData();
	const FJY_BlessingEntry* BlessingEntry = BlessingData->FindBlessing(ElementTag, ActionTag);
	if (ensureMsgf(BlessingEntry != nullptr && BlessingEntry->Levels.Num() > 0, TEXT("DA_JY_BlessingData에 %s / %s 줄이 없거나 Levels가 비어 있음"), *ElementTag.ToString(), *ActionTag.ToString()) == false)
		return;

	const int32 OwnedBlessingIndex = FindOwnedBlessingIndex(ActionTag);
	if (OwnedBlessingIndex == INDEX_NONE)
	{
		FJY_OwnedBlessing NewOwnedBlessing;
		NewOwnedBlessing.ElementTag = ElementTag;
		NewOwnedBlessing.ActionTag = ActionTag;
		OwnedBlessings.Add(NewOwnedBlessing);
		return;
	}

	FJY_OwnedBlessing& OwnedBlessing = OwnedBlessings[OwnedBlessingIndex];
	if (OwnedBlessing.ElementTag == ElementTag)
	{
		OwnedBlessing.Level = FMath::Min(OwnedBlessing.Level + 1, BlessingEntry->Levels.Num());
		return;
	}

	/* 같은 행동의 다른 축복 — 1레벨부터 다시. 밀려난 계열이 0개가 되면 딸린 축복도 사라진다 */
	const FGameplayTag ReplacedElementTag = OwnedBlessing.ElementTag;
	OwnedBlessing.ElementTag = ElementTag;
	OwnedBlessing.Level = 1;
	RemoveBlessingsWithoutElement(ReplacedElementTag);
}

// [Server]
void UJY_OwnedBlessingComponent::AddPassiveBlessing(const FGameplayTag& ElementTag)
{
	const UJY_PassiveBlessingData* PassiveBlessingData = UJY_AssetManager::Get().GetPassiveBlessingData();
	const FJY_PassiveBlessingEntry* PassiveEntry = PassiveBlessingData->FindPassive(ElementTag);
	if (ensureMsgf(PassiveEntry != nullptr && PassiveEntry->Levels.Num() > 0, TEXT("DA_JY_PassiveBlessingData에 %s 줄이 없거나 Levels가 비어 있음"), *ElementTag.ToString()) == false)
		return;

	if (ensureMsgf(HasElementBlessing(ElementTag) == true, TEXT("%s 패시브는 그 계열 행동 축복을 가진 뒤에만 얻는다"), *ElementTag.ToString()) == false)
		return;

	auto IsSameElement = [&ElementTag](const FJY_OwnedPassiveBlessing& OwnedPassiveBlessing)
	{
		return OwnedPassiveBlessing.ElementTag == ElementTag;
	};
	FJY_OwnedPassiveBlessing* OwnedPassiveBlessing = OwnedPassiveBlessings.FindByPredicate(IsSameElement);
	if (OwnedPassiveBlessing == nullptr)
	{
		FJY_OwnedPassiveBlessing NewOwnedPassiveBlessing;
		NewOwnedPassiveBlessing.ElementTag = ElementTag;
		OwnedPassiveBlessings.Add(NewOwnedPassiveBlessing);
		return;
	}

	OwnedPassiveBlessing->Level = FMath::Min(OwnedPassiveBlessing->Level + 1, PassiveEntry->Levels.Num());
}

// [Server]
void UJY_OwnedBlessingComponent::AddDuoBlessing(const FGameplayTag& DuoTag)
{
	const UJY_DuoBlessingData* DuoBlessingData = UJY_AssetManager::Get().GetDuoBlessingData();
	const FJY_DuoBlessingEntry* DuoEntry = DuoBlessingData->FindDuo(DuoTag);
	if (ensureMsgf(DuoEntry != nullptr, TEXT("DA_JY_DuoBlessingData에 %s 줄이 없음"), *DuoTag.ToString()) == false)
		return;

	for (const FGameplayTag& RequiredElementTag : DuoEntry->RequiredElementTags)
	{
		if (ensureMsgf(HasElementBlessing(RequiredElementTag) == true, TEXT("%s는 %s 행동 축복을 가진 뒤에만 얻는다"), *DuoTag.ToString(), *RequiredElementTag.ToString()) == false)
			return;
	}

	OwnedDuoTags.AddTag(DuoTag);
}

// [Server]
const FJY_BlessingEntry* UJY_OwnedBlessingComponent::FindActionBlessing(const FGameplayTag& ActionTag) const
{
	const int32 OwnedBlessingIndex = FindOwnedBlessingIndex(ActionTag);
	if (OwnedBlessingIndex == INDEX_NONE)
		return nullptr;

	const FJY_OwnedBlessing& OwnedBlessing = OwnedBlessings[OwnedBlessingIndex];
	const UJY_BlessingData* BlessingData = UJY_AssetManager::Get().GetBlessingData();
	return BlessingData->FindBlessing(OwnedBlessing.ElementTag, OwnedBlessing.ActionTag);
}

// [Server]
int32 UJY_OwnedBlessingComponent::GetActionIncreaseRate(const FGameplayTag& ActionTag) const
{
	const int32 OwnedBlessingIndex = FindOwnedBlessingIndex(ActionTag);
	if (OwnedBlessingIndex == INDEX_NONE)
		return 0;

	const FJY_OwnedBlessing& OwnedBlessing = OwnedBlessings[OwnedBlessingIndex];
	const UJY_BlessingData* BlessingData = UJY_AssetManager::Get().GetBlessingData();
	const FJY_BlessingEntry* BlessingEntry = BlessingData->FindBlessing(OwnedBlessing.ElementTag, OwnedBlessing.ActionTag);
	const FJY_BlessingLevel& BlessingLevel = BlessingEntry->Levels[OwnedBlessing.Level - 1];

	return BlessingLevel.ActionIncreaseRate;
}

// [Server]
int32 UJY_OwnedBlessingComponent::GetElementIncreaseRate(const FGameplayTag& ElementTag) const
{
	auto IsSameElement = [&ElementTag](const FJY_OwnedPassiveBlessing& OwnedPassiveBlessing)
	{
		return OwnedPassiveBlessing.ElementTag == ElementTag;
	};
	const FJY_OwnedPassiveBlessing* OwnedPassiveBlessing = OwnedPassiveBlessings.FindByPredicate(IsSameElement);
	if (OwnedPassiveBlessing == nullptr)
		return 0;

	const UJY_PassiveBlessingData* PassiveBlessingData = UJY_AssetManager::Get().GetPassiveBlessingData();
	const FJY_PassiveBlessingEntry* PassiveEntry = PassiveBlessingData->FindPassive(ElementTag);
	const FJY_PassiveBlessingLevel& PassiveLevel = PassiveEntry->Levels[OwnedPassiveBlessing->Level - 1];

	return PassiveLevel.ElementIncreaseRate;
}

// [Server]
int32 UJY_OwnedBlessingComponent::GetDuoIncreaseRate(const FGameplayTag& AttackElementTag, const FGameplayTagContainer& TargetStatusTags) const
{
	if (OwnedDuoTags.IsEmpty() == true)
		return 0;

	int32 IncreaseRate = 0;
	const UJY_DuoBlessingData* DuoBlessingData = UJY_AssetManager::Get().GetDuoBlessingData();
	for (const FGameplayTag& DuoTag : OwnedDuoTags)
	{
		const FJY_DuoBlessingEntry* DuoEntry = DuoBlessingData->FindDuo(DuoTag);
		if (DuoEntry->TargetElementTag != AttackElementTag || TargetStatusTags.HasTagExact(DuoEntry->ConditionStatusTag) == false)
			continue;

		IncreaseRate += DuoEntry->IncreaseRate;
	}

	return IncreaseRate;
}

int32 UJY_OwnedBlessingComponent::FindOwnedBlessingIndex(const FGameplayTag& ActionTag) const
{
	auto IsSameAction = [&ActionTag](const FJY_OwnedBlessing& OwnedBlessing)
	{
		return OwnedBlessing.ActionTag == ActionTag;
	};

	return OwnedBlessings.IndexOfByPredicate(IsSameAction);
}

bool UJY_OwnedBlessingComponent::HasElementBlessing(const FGameplayTag& ElementTag) const
{
	auto IsSameElement = [&ElementTag](const FJY_OwnedBlessing& OwnedBlessing)
	{
		return OwnedBlessing.ElementTag == ElementTag;
	};

	return OwnedBlessings.ContainsByPredicate(IsSameElement);
}

// [Server]
void UJY_OwnedBlessingComponent::RemoveBlessingsWithoutElement(const FGameplayTag& ElementTag)
{
	if (HasElementBlessing(ElementTag) == true)
		return;

	auto IsSameElement = [&ElementTag](const FJY_OwnedPassiveBlessing& OwnedPassiveBlessing)
	{
		return OwnedPassiveBlessing.ElementTag == ElementTag;
	};
	OwnedPassiveBlessings.RemoveAll(IsSameElement);

	if (OwnedDuoTags.IsEmpty() == true)
		return;

	/* 도는 중에 묶음을 고치지 않게 지울 태그를 먼저 모은다 */
	FGameplayTagContainer RemovedDuoTags;
	const UJY_DuoBlessingData* DuoBlessingData = UJY_AssetManager::Get().GetDuoBlessingData();
	for (const FGameplayTag& DuoTag : OwnedDuoTags)
	{
		const FJY_DuoBlessingEntry* DuoEntry = DuoBlessingData->FindDuo(DuoTag);
		if (DuoEntry->RequiredElementTags.HasTagExact(ElementTag) == true)
		{
			RemovedDuoTags.AddTag(DuoTag);
		}
	}
	OwnedDuoTags.RemoveTags(RemovedDuoTags);
}
