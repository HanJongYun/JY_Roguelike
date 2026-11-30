#include "Player/JY_CheatSetData.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_CheatSetData)

const FJY_CheatSetEntry* UJY_CheatSetData::FindCheatSet(FName SetName) const
{
	auto IsSameSet = [SetName](const FJY_CheatSetEntry& Entry)
	{
		return Entry.SetName == SetName;
	};
	return CheatSets.FindByPredicate(IsSameSet);
}
