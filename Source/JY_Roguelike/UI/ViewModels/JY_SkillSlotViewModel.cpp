#include "UI/ViewModels/JY_SkillSlotViewModel.h"
#include "Skill/JY_SkillData.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_SkillSlotViewModel)

// [OwnClient]
void UJY_SkillSlotViewModel::SetKeyText(const FText& InKeyText)
{
	UE_MVVM_SET_PROPERTY_VALUE(KeyText, InKeyText);
}

/* 스킬이 그대로면 알리지 않는다 — 어빌리티 목록은 스킬과 상관없는 변화로도 다시 복제된다 */
// [OwnClient]
void UJY_SkillSlotViewModel::SetSkill(const FJY_SkillEntry* SkillEntry)
{
	const bool bNewHasSkill = SkillEntry != nullptr;
	const TSoftObjectPtr<UTexture2D> NewIcon = bNewHasSkill == true ? SkillEntry->Icon : TSoftObjectPtr<UTexture2D>();
	if (bHasSkill == bNewHasSkill && Icon == NewIcon)
		return;

	bHasSkill = bNewHasSkill;
	Icon = NewIcon;
	OnSkillChanged.Broadcast();
}

// [OwnClient]
void UJY_SkillSlotViewModel::SetCooldown(double InCooldownEndTime, float InCooldownDuration)
{
	CooldownEndTime = InCooldownEndTime;
	CooldownDuration = InCooldownDuration;
}

// [OwnClient]
void UJY_SkillSlotViewModel::SetIconTint(const FLinearColor& InIconTint)
{
	UE_MVVM_SET_PROPERTY_VALUE(IconTint, InIconTint);
}

// [OwnClient]
void UJY_SkillSlotViewModel::SetBorderColor(const FLinearColor& InBorderColor)
{
	UE_MVVM_SET_PROPERTY_VALUE(BorderColor, InBorderColor);
}
