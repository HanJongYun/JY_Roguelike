#include "Combat/JY_StatusEffectData.h"

#include "Mass/JY_MassTypes.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_StatusEffectData)

const FJY_StatusEffectEntry* UJY_StatusEffectData::FindStatusEffect(const FGameplayTag& StatusTag) const
{
	auto IsSameStatus = [&StatusTag](const FJY_StatusEffectEntry& Entry)
	{
		return Entry.StatusTag == StatusTag;
	};
	return StatusEffects.FindByPredicate(IsSameStatus);
}

/* Mass 적의 복제 값(StatusFlags)이 uint8 비트라 앞의 8종까지만 번호를 준다 */
int32 UJY_StatusEffectData::FindStatusEffectIndex(const FGameplayTag& StatusTag) const
{
	auto IsSameStatus = [&StatusTag](const FJY_StatusEffectEntry& Entry)
	{
		return Entry.StatusTag == StatusTag;
	};
	const int32 StatusIndex = StatusEffects.IndexOfByPredicate(IsSameStatus);
	if (StatusIndex == INDEX_NONE)
		return INDEX_NONE;

	if (ensureMsgf(StatusIndex < JY_Mass::MaxStatusCount, TEXT("DA_JY_StatusEffectData의 %s가 %d번째 — Mass 적은 앞의 %d종만 걸린다"), *StatusTag.ToString(), StatusIndex + 1, JY_Mass::MaxStatusCount) == false)
		return INDEX_NONE;

	return StatusIndex;
}

void UJY_StatusEffectData::AppendStatusTags(uint8 StatusFlags, FGameplayTagContainer& OutStatusTags) const
{
	const int32 StatusCount = FMath::Min(StatusEffects.Num(), JY_Mass::MaxStatusCount);
	for (int32 StatusIndex = 0; StatusIndex < StatusCount; ++StatusIndex)
	{
		const uint8 StatusBit = static_cast<uint8>(1 << StatusIndex);
		if ((StatusFlags & StatusBit) != 0)
		{
			OutStatusTags.AddTag(StatusEffects[StatusIndex].StatusTag);
		}
	}
}

float UJY_StatusEffectData::ComputeMassTimeScale(uint8 StatusFlags) const
{
	if (StatusFlags == 0)
		return 1.0f;

	float TimeScale = 1.0f;
	const int32 StatusCount = FMath::Min(StatusEffects.Num(), JY_Mass::MaxStatusCount);
	for (int32 StatusIndex = 0; StatusIndex < StatusCount; ++StatusIndex)
	{
		const uint8 StatusBit = static_cast<uint8>(1 << StatusIndex);
		if ((StatusFlags & StatusBit) != 0)
		{
			TimeScale *= StatusEffects[StatusIndex].MassTimeScale;
		}
	}
	return TimeScale;
}

bool UJY_StatusEffectData::IsMassEnemyStopped(uint8 StatusFlags) const
{
	const float TimeScale = ComputeMassTimeScale(StatusFlags);
	return TimeScale <= 0.0f;
}

/* 게이지 = 상태 칸 수치(Magnitude). 게이지에 비례해 느려진다 — 가득 차면 MassFullGaugeStatusTag 상태(얼음)로 넘어간다 */
float UJY_StatusEffectData::ComputeMassSpeedScale(const FJY_EnemyStatusFragment& Status) const
{
	if (Status.ActiveFlags == 0)
		return 1.0f;

	float SpeedScale = ComputeMassTimeScale(Status.ActiveFlags);
	const int32 StatusCount = FMath::Min(StatusEffects.Num(), JY_Mass::MaxStatusCount);
	for (int32 StatusIndex = 0; StatusIndex < StatusCount; ++StatusIndex)
	{
		const FJY_StatusEffectEntry& StatusEffectEntry = StatusEffects[StatusIndex];
		const uint8 StatusBit = static_cast<uint8>(1 << StatusIndex);
		if (StatusEffectEntry.MassGaugePerHit <= 0.0f || (Status.ActiveFlags & StatusBit) == 0)
			continue;

		const float Gauge = Status.Slots[StatusIndex].Magnitude;
		SpeedScale *= 1.0f - StatusEffectEntry.MassMaxSlow * Gauge;
	}
	return SpeedScale;
}
