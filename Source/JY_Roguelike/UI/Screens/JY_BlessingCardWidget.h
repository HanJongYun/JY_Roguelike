#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "JY_BlessingCardWidget.generated.h"

class UImage;
class UJY_BlessingCardViewModel;

/* 카드가 눌림 — 몇 번째 카드인지 */
DECLARE_DELEGATE_OneParam(FJY_BlessingCardSelectedDelegate, int32 /*OptionIndex*/);

/* 축복 3택1 카드 1장 — 카드 전체가 버튼. 아이콘·이름·레벨·설명·상황을 보여 준다 */
UCLASS(Abstract, Blueprintable, meta = (DisableNativeTick))
class UJY_BlessingCardWidget : public UCommonButtonBase
{
	GENERATED_BODY()

protected:
	virtual void NativeOnClicked() override;

public:
	/* 이 카드의 ViewModel과 카드 번호 지정 */
	void SetCard(UJY_BlessingCardViewModel* InCardViewModel, int32 InOptionIndex);

public:
	/* 델리게이트 */

	/* 이 카드가 눌림 — 3택1 화면이 듣는다 */
	FJY_BlessingCardSelectedDelegate OnCardSelected;

protected:
	/* WBP_JY_BlessingCard 안의 같은 이름 위젯과 연결 (BindWidget) */

	/* 축복 아이콘 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> IconImage;

private:
	/* 서버가 보낸 카드 목록에서 이 카드의 번호 */
	int32 OptionIndex = INDEX_NONE;
};
