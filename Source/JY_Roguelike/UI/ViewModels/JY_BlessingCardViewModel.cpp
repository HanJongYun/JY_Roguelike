#include "UI/ViewModels/JY_BlessingCardViewModel.h"
#include "Blessing/JY_BlessingChoiceTypes.h"
#include "Blessing/JY_BlessingData.h"
#include "Combat/JY_StatusEffectData.h"
#include "System/JY_AssetManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_BlessingCardViewModel)

/* 카드에 든 태그로 표의 줄을 찾는다 — 서버가 같은 표에서 뽑아 보냈으므로 줄은 반드시 있다 */
// [OwnClient]
void UJY_BlessingCardViewModel::SetOption(const FJY_BlessingChoiceOption& Option)
{
	const UJY_BlessingData* BlessingData = UJY_AssetManager::Get().GetBlessingData();

	switch (Option.Kind)
	{
	case EJY_BlessingKind::Action:
		SetActionOption(*BlessingData, Option);
		break;
	case EJY_BlessingKind::Passive:
		SetPassiveOption(*BlessingData, Option);
		break;
	case EJY_BlessingKind::Duo:
		SetDuoOption(*BlessingData, Option);
		break;
	}
}

// [OwnClient]
void UJY_BlessingCardViewModel::SetActionOption(const UJY_BlessingData& BlessingData, const FJY_BlessingChoiceOption& Option)
{
	const FJY_BlessingEntry* BlessingEntry = BlessingData.FindBlessing(Option.ElementTag, Option.ActionTag);
	const bool bLevelUp = Option.CurrentLevel > 0;
	const int32 CurrentRate = bLevelUp == true ? BlessingEntry->Levels[Option.CurrentLevel - 1].ActionIncreaseRate : 0;
	const int32 NextRate = BlessingEntry->Levels[Option.CurrentLevel].ActionIncreaseRate;

	Icon = BlessingEntry->Icon;
	UE_MVVM_SET_PROPERTY_VALUE(DisplayName, BlessingEntry->DisplayName);
	UE_MVVM_SET_PROPERTY_VALUE(LevelText, MakeLevelText(BlessingData, Option.CurrentLevel));

	FText NewDescription = FText::Format(BlessingEntry->Description, MakeRateText(BlessingData, CurrentRate, NextRate, bLevelUp));

	/* 상태이상을 거는 축복이면 그 상태이상의 수치 줄을 아래에 붙인다 — 틱 피해는 서버가 계산한 실제 값 */
	const FJY_StatusEffectEntry* StatusEffectEntry = BlessingEntry->StatusTag.IsValid() == true ? UJY_AssetManager::Get().GetStatusEffectData()->FindStatusEffect(BlessingEntry->StatusTag) : nullptr;
	if (StatusEffectEntry != nullptr && StatusEffectEntry->CardFormat.IsEmpty() == false)
	{
		FNumberFormattingOptions NumberOptions;
		NumberOptions.MaximumFractionalDigits = 2;
		const FText DurationText = FText::AsNumber(StatusEffectEntry->MassDurationSeconds, &NumberOptions);
		const FText IntervalText = FText::AsNumber(StatusEffectEntry->MassTickIntervalSeconds, &NumberOptions);
		const FText TickDamageText = FText::AsNumber(Option.StatusTickDamage, &NumberOptions);
		const FText StatusLine = FText::Format(StatusEffectEntry->CardFormat, DurationText, IntervalText, TickDamageText);
		NewDescription = FText::Format(INVTEXT("{0}\n{1}"), NewDescription, StatusLine);
	}
	UE_MVVM_SET_PROPERTY_VALUE(Description, NewDescription);

	if (Option.ReplacedElementTag.IsValid() == true)
	{
		UE_MVVM_SET_PROPERTY_VALUE(StateText, MakeReplaceStateText(BlessingData, Option));
	}
	else
	{
		UE_MVVM_SET_PROPERTY_VALUE(StateText, bLevelUp == true ? BlessingData.LevelUpStateText : BlessingData.NewStateText);
	}
}

// [OwnClient]
void UJY_BlessingCardViewModel::SetPassiveOption(const UJY_BlessingData& BlessingData, const FJY_BlessingChoiceOption& Option)
{
	const FJY_PassiveBlessingEntry* PassiveEntry = BlessingData.FindPassive(Option.ElementTag);
	const bool bLevelUp = Option.CurrentLevel > 0;
	const int32 CurrentRate = bLevelUp == true ? PassiveEntry->Levels[Option.CurrentLevel - 1].ElementIncreaseRate : 0;
	const int32 NextRate = PassiveEntry->Levels[Option.CurrentLevel].ElementIncreaseRate;

	Icon = PassiveEntry->Icon;
	UE_MVVM_SET_PROPERTY_VALUE(DisplayName, PassiveEntry->DisplayName);
	UE_MVVM_SET_PROPERTY_VALUE(LevelText, MakeLevelText(BlessingData, Option.CurrentLevel));
	UE_MVVM_SET_PROPERTY_VALUE(Description, FText::Format(PassiveEntry->Description, MakeRateText(BlessingData, CurrentRate, NextRate, bLevelUp)));
	UE_MVVM_SET_PROPERTY_VALUE(StateText, bLevelUp == true ? BlessingData.LevelUpStateText : BlessingData.NewStateText);
}

/* Duo는 레벨이 없다 */
// [OwnClient]
void UJY_BlessingCardViewModel::SetDuoOption(const UJY_BlessingData& BlessingData, const FJY_BlessingChoiceOption& Option)
{
	const FJY_DuoBlessingEntry* DuoEntry = BlessingData.FindDuo(Option.DuoTag);

	Icon = DuoEntry->Icon;
	UE_MVVM_SET_PROPERTY_VALUE(DisplayName, DuoEntry->DisplayName);
	UE_MVVM_SET_PROPERTY_VALUE(LevelText, FText::GetEmpty());
	UE_MVVM_SET_PROPERTY_VALUE(Description, FText::Format(DuoEntry->Description, MakeRateText(BlessingData, 0, DuoEntry->IncreaseRate, false)));
	UE_MVVM_SET_PROPERTY_VALUE(StateText, BlessingData.DuoStateText);
}

// [OwnClient]
FText UJY_BlessingCardViewModel::MakeRateText(const UJY_BlessingData& BlessingData, int32 CurrentRate, int32 NextRate, bool bLevelUp) const
{
	/* 만분율 → 퍼센트 (2000 → 20) */
	const float PercentPerRate = 0.01f;
	FNumberFormattingOptions NumberOptions;
	NumberOptions.MaximumFractionalDigits = 1;
	const FText NextText = FText::AsNumber(NextRate * PercentPerRate, &NumberOptions);
	if (bLevelUp == false)
		return FText::Format(BlessingData.RateFormat, NextText);

	const FText CurrentText = FText::AsNumber(CurrentRate * PercentPerRate, &NumberOptions);
	return FText::Format(BlessingData.RateLevelUpFormat, CurrentText, NextText);
}

// [OwnClient]
FText UJY_BlessingCardViewModel::MakeLevelText(const UJY_BlessingData& BlessingData, int32 CurrentLevel) const
{
	if (CurrentLevel == 0)
		return FText::Format(BlessingData.LevelFormat, 1);

	return FText::Format(BlessingData.LevelUpFormat, CurrentLevel, CurrentLevel + 1);
}

/* 사라지는 것은 지금 가진 축복이라 그 줄도 표에 반드시 있다 */
// [OwnClient]
FText UJY_BlessingCardViewModel::MakeReplaceStateText(const UJY_BlessingData& BlessingData, const FJY_BlessingChoiceOption& Option) const
{
	const FJY_BlessingEntry* ReplacedEntry = BlessingData.FindBlessing(Option.ReplacedElementTag, Option.ActionTag);
	const FText ReplaceText = FText::Format(BlessingData.ReplaceStateFormat, ReplacedEntry->DisplayName, Option.ReplacedLevel);

	TArray<FText> RemovedNames;
	if (Option.bRemovesPassive == true)
	{
		const FJY_PassiveBlessingEntry* PassiveEntry = BlessingData.FindPassive(Option.ReplacedElementTag);
		RemovedNames.Add(PassiveEntry->DisplayName);
	}
	for (const FGameplayTag& DuoTag : Option.RemovedDuoTags)
	{
		const FJY_DuoBlessingEntry* DuoEntry = BlessingData.FindDuo(DuoTag);
		RemovedNames.Add(DuoEntry->DisplayName);
	}

	if (RemovedNames.IsEmpty() == true)
		return ReplaceText;

	const FText RemovedText = FText::Format(BlessingData.AlsoRemovedFormat, FText::Join(INVTEXT(", "), RemovedNames));
	return FText::Format(INVTEXT("{0}\n{1}"), ReplaceText, RemovedText);
}
