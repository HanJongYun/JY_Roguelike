#pragma once

#include "CoreMinimal.h"
#include "UI/Foundation/JY_ScreenWidget.h"
#include "Blessing/JY_BlessingChoiceTypes.h"
#include "JY_BlessingChoiceScreen.generated.h"

class UDynamicEntryBox;
class UJY_BlessingCardViewModel;

/* 축복 3택1 화면 — 서버가 보낸 카드를 늘어놓고, 고른 번호를 서버에 보낸 뒤 닫힌다. 떠 있는 동안 게임 정지, 고르기 전에는 닫을 수 없다 */
UCLASS(Abstract, Blueprintable)
class UJY_BlessingChoiceScreen : public UJY_ScreenWidget
{
	GENERATED_BODY()

public:
	UJY_BlessingChoiceScreen(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnActivated() override;
	virtual bool NativeOnHandleBackAction() override;

public:
	/* 띄울 카드 지정 — 켜지기 전에 PushScreen의 InitFunc에서 부른다 */
	void SetOptions(const TArray<FJY_BlessingChoiceOption>& InOptions);

private:
	/* 카드가 눌림 → 서버에 번호를 보내고 화면 닫기 */
	void HandleCardSelected(int32 OptionIndex);

protected:
	/* WBP_JY_BlessingChoice 안의 같은 이름 위젯과 연결 (BindWidget) */

	/* 카드(WBP_JY_BlessingCard)를 카드 수만큼 담는 칸 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UDynamicEntryBox> CardBox;

private:
	/* 서버가 보낸 카드 — 번호가 서버가 뽑아 둔 순서와 같다 */
	UPROPERTY(Transient)
	TArray<FJY_BlessingChoiceOption> Options;

	/* 카드마다 하나 */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UJY_BlessingCardViewModel>> CardViewModels;
};
