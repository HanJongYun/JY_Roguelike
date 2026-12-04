#include "UI/Screens/JY_SkillBarWidget.h"
#include "UI/Screens/JY_SkillSlotWidget.h"
#include "UI/JY_UIManagerSubsystem.h"
#include "UI/ViewModels/JY_SkillBarViewModel.h"
#include "UI/ViewModels/JY_SkillSlotViewModel.h"
#include "Components/DynamicEntryBox.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_SkillBarWidget)

/* 화면에 다시 붙을 때마다 불려서 칸을 비우고 다시 채운다 */
// [OwnClient]
void UJY_SkillBarWidget::NativeConstruct() //override
{
	Super::NativeConstruct();

	SlotBox->Reset();
	SlotWidgets.Reset();

	UJY_UIManagerSubsystem* UIManager = ULocalPlayer::GetSubsystem<UJY_UIManagerSubsystem>(GetOwningLocalPlayer());
	SkillBarViewModel = UIManager->GetOrCreateViewModel<UJY_SkillBarViewModel>();

	const TArray<TObjectPtr<UJY_SkillSlotViewModel>>& SlotViewModels = SkillBarViewModel->GetSlots();
	for (UJY_SkillSlotViewModel* SlotViewModel : SlotViewModels)
	{
		UJY_SkillSlotWidget* SlotWidget = SlotBox->CreateEntry<UJY_SkillSlotWidget>();
		SlotWidget->SetSlot(SlotViewModel);
		SlotWidgets.Add(SlotWidget);
	}
}

/* 쿨타임 덮개는 매 프레임 줄어든다 — 칸마다 Tick을 켜지 않고 여기 하나에서 돌린다 */
// [OwnClient]
void UJY_SkillBarWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime) //override
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	SkillBarViewModel->Update();

	const double WorldTime = GetWorld()->GetTimeSeconds();
	for (UJY_SkillSlotWidget* SlotWidget : SlotWidgets)
	{
		SlotWidget->UpdateCooldown(WorldTime);
	}
}
