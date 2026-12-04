#include "Blessing/JY_BlessingData.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_BlessingData)

const FJY_BlessingEntry* UJY_BlessingData::FindBlessing(const FGameplayTag& ElementTag, const FGameplayTag& ActionTag) const
{
	auto IsSameBlessing = [&ElementTag, &ActionTag](const FJY_BlessingEntry& Entry)
	{
		return Entry.ElementTag == ElementTag && Entry.ActionTag == ActionTag;
	};
	return Blessings.FindByPredicate(IsSameBlessing);
}

const FJY_PassiveBlessingEntry* UJY_BlessingData::FindPassive(const FGameplayTag& ElementTag) const
{
	auto IsSameElement = [&ElementTag](const FJY_PassiveBlessingEntry& Entry)
	{
		return Entry.ElementTag == ElementTag;
	};
	return Passives.FindByPredicate(IsSameElement);
}

const FJY_DuoBlessingEntry* UJY_BlessingData::FindDuo(const FGameplayTag& DuoTag) const
{
	auto IsSameDuo = [&DuoTag](const FJY_DuoBlessingEntry& Entry)
	{
		return Entry.DuoTag == DuoTag;
	};
	return Duos.FindByPredicate(IsSameDuo);
}

FLinearColor UJY_BlessingData::GetElementColor(const FGameplayTag& ElementTag) const
{
	const FLinearColor* ElementColor = ElementColors.Find(ElementTag);
	ensureMsgf(ElementColor != nullptr, TEXT("DA_JY_BlessingData ElementColors에 %s 색이 없음"), *ElementTag.ToString());
	return ElementColor != nullptr ? *ElementColor : FLinearColor::White;
}
