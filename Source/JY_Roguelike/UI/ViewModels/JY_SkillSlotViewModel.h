#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "JY_SkillSlotViewModel.generated.h"

class UTexture2D;
struct FJY_SkillEntry;

/* HUD 스킬 칸 하나의 표시 값 — 칸마다 인스턴스 1개 */
UCLASS(BlueprintType)
class UJY_SkillSlotViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	void SetKeyText(const FText& InKeyText);

	/* 이 칸의 스킬 바꾸기 (nullptr = 빈 칸) */
	void SetSkill(const FJY_SkillEntry* SkillEntry);

	/* 쿨타임이 끝나는 시각(월드 시간)과 전체 길이. 쿨타임이 없으면 둘 다 0 */
	void SetCooldown(double InCooldownEndTime, float InCooldownDuration);

	void SetIconTint(const FLinearColor& InIconTint);

	void SetBorderColor(const FLinearColor& InBorderColor);

	bool HasSkill() const { return bHasSkill; }
	const TSoftObjectPtr<UTexture2D>& GetIcon() const { return Icon; }
	double GetCooldownEndTime() const { return CooldownEndTime; }
	float GetCooldownDuration() const { return CooldownDuration; }

public:
	/* 델리게이트 */

	/* 칸의 스킬이 바뀜 — 칸 위젯이 아이콘을 다시 그린다 */
	FSimpleMulticastDelegate OnSkillChanged;

private:
	/* 위젯이 바인딩하는 값 — WBP_JY_SkillSlot의 ViewModel "SkillSlot" (Creation Type = Manual) */

	/* 키 글자 (예: 1) → KeyText */
	UPROPERTY(BlueprintReadOnly, Transient, FieldNotify, Category = "JY|Skill", meta = (AllowPrivateAccess))
	FText KeyText;

	/* 아이콘 색 — 지금 못 쓰면 어둡게 → IconImage 색 */
	UPROPERTY(BlueprintReadOnly, Transient, FieldNotify, Category = "JY|Skill", meta = (AllowPrivateAccess))
	FLinearColor IconTint = FLinearColor::White;

	/* 테두리 색 — 축복이 붙은 스킬은 계열 색 → BorderImage 색 */
	UPROPERTY(BlueprintReadOnly, Transient, FieldNotify, Category = "JY|Skill", meta = (AllowPrivateAccess))
	FLinearColor BorderColor = FLinearColor::White;

private:
	/* 칸 위젯이 직접 읽는 값 — 아이콘은 Soft 참조라, 쿨타임은 매 프레임 그려서 바인딩하지 않는다 */

	bool bHasSkill = false;

	TSoftObjectPtr<UTexture2D> Icon;

	double CooldownEndTime = 0.0;

	float CooldownDuration = 0.0f;
};
