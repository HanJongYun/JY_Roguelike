#include "Blessing/JY_PassiveBlessingData.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_PassiveBlessingData)

const FJY_PassiveBlessingEntry* UJY_PassiveBlessingData::FindPassive(const FGameplayTag& ElementTag) const
{
	auto IsSameElement = [&ElementTag](const FJY_PassiveBlessingEntry& Entry)
	{
		return Entry.ElementTag == ElementTag;
	};
	return Passives.FindByPredicate(IsSameElement);
}
