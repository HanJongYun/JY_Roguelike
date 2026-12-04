#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "JY_SkillBarWidget.generated.h"

class UDynamicEntryBox;
class UJY_SkillBarViewModel;
class UJY_SkillSlotWidget;

/* HUD 스킬 바 — 스킬 칸(WBP_JY_SkillSlot)을 슬롯 수만큼 늘어놓는다 */
UCLASS(Abstract, Blueprintable)
class UJY_SkillBarWidget : public UCommonUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

protected:
	/* WBP_JY_SkillBar 안의 같은 이름 위젯과 연결 (BindWidget) */

	/* 스킬 칸을 슬롯 수만큼 담는 칸 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UDynamicEntryBox> SlotBox;

private:
	UPROPERTY(Transient)
	TObjectPtr<UJY_SkillBarViewModel> SkillBarViewModel;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UJY_SkillSlotWidget>> SlotWidgets;
};
