#include "Blessing/JY_DuoBlessingData.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_DuoBlessingData)

const FJY_DuoBlessingEntry* UJY_DuoBlessingData::FindDuo(const FGameplayTag& DuoTag) const
{
	auto IsSameDuo = [&DuoTag](const FJY_DuoBlessingEntry& Entry)
	{
		return Entry.DuoTag == DuoTag;
	};
	return Duos.FindByPredicate(IsSameDuo);
}
