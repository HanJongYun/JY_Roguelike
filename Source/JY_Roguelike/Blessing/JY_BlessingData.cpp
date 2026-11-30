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
