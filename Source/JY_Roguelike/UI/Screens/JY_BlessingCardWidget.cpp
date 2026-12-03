#include "UI/Screens/JY_BlessingCardWidget.h"
#include "UI/ViewModels/JY_BlessingCardViewModel.h"
#include "View/MVVMView.h"
#include "Components/Image.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_BlessingCardWidget)

/* 카드마다 ViewModel이 따로라 Resolver(클래스당 1개) 대신 Manual — 화면이 카드마다 직접 넣는다 */
// [OwnClient]
void UJY_BlessingCardWidget::SetCard(UJY_BlessingCardViewModel* InCardViewModel, int32 InOptionIndex)
{
	OptionIndex = InOptionIndex;

	/* 아이콘은 바뀌지 않아 바인딩 대신 1번 설정 — Soft 참조라 필요할 때 비동기로 읽힌다 */
	IconImage->SetBrushFromSoftTexture(InCardViewModel->GetIcon());

	/* WBP에 ViewModel이 없으면(설정 실수) 바인딩이 안 걸려 카드가 기본 글자 그대로 보인다 */
	UMVVMView* View = GetExtension<UMVVMView>();
	if (ensureMsgf(View != nullptr, TEXT("%s: WBP에 ViewModel \"BlessingCard\"(Manual)가 없음"), *GetClass()->GetName()) == false)
		return;

	View->SetViewModelByClass(InCardViewModel);
}

// [OwnClient]
void UJY_BlessingCardWidget::NativeOnClicked() //override
{
	Super::NativeOnClicked();

	OnCardSelected.ExecuteIfBound(OptionIndex);
}
