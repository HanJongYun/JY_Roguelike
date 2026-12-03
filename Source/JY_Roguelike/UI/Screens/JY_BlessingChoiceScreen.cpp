#include "UI/Screens/JY_BlessingChoiceScreen.h"
#include "UI/Screens/JY_BlessingCardWidget.h"
#include "UI/ViewModels/JY_BlessingCardViewModel.h"
#include "Player/JY_PlayerController.h"
#include "Components/DynamicEntryBox.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_BlessingChoiceScreen)

/* 고르는 동안 게임이 멈춘다 (U24) — 정지·해제는 부모가 켜짐·꺼짐에 맞춰 서버에 요청한다 */
UJY_BlessingChoiceScreen::UJY_BlessingChoiceScreen(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bPauseGame = true;
}

// [OwnClient]
void UJY_BlessingChoiceScreen::SetOptions(const TArray<FJY_BlessingChoiceOption>& InOptions)
{
	Options = InOptions;
}

/* 다른 화면에 가려졌다 다시 켜질 때도 불리므로 매번 비우고 다시 채운다 */
/* Reset(false)는 카드 위젯을 풀에 돌려놓아 CreateEntry가 재사용한다 (DynamicEntryBoxBase.cpp:38) — 재사용돼도 구독이 겹치지 않게 BindUObject로 덮어쓴다 */
// [OwnClient]
void UJY_BlessingChoiceScreen::NativeOnActivated() //override
{
	Super::NativeOnActivated();

	CardBox->Reset(false);
	CardViewModels.Reset();

	for (int32 OptionIndex = 0; OptionIndex < Options.Num(); ++OptionIndex)
	{
		UJY_BlessingCardViewModel* CardViewModel = NewObject<UJY_BlessingCardViewModel>(this);
		CardViewModel->SetOption(Options[OptionIndex]);
		CardViewModels.Add(CardViewModel);

		UJY_BlessingCardWidget* CardWidget = CardBox->CreateEntry<UJY_BlessingCardWidget>();
		CardWidget->SetCard(CardViewModel, OptionIndex);
		CardWidget->OnCardSelected.BindUObject(this, &ThisClass::HandleCardSelected);
	}
}

/* 뒤로가기(Tab·Esc)를 처리한 것으로 돌려 기본 동작인 닫기를 막는다 (CommonActivatableWidget.cpp HandleBackAction) — 보상을 안 고르고 넘어가는 길을 없앤다 (J8) */
// [OwnClient]
bool UJY_BlessingChoiceScreen::NativeOnHandleBackAction() //override
{
	return true;
}

/* 번호만 보낸다 — 어떤 축복인지는 서버가 뽑아 둔 카드에서 꺼낸다. 닫히면 부모가 정지를 푼다 */
// [OwnClient]
void UJY_BlessingChoiceScreen::HandleCardSelected(int32 OptionIndex)
{
	AJY_PlayerController* PC = GetOwningPlayer<AJY_PlayerController>();
	PC->Server_ChooseBlessing(OptionIndex);

	DeactivateWidget();
}
