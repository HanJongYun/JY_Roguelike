#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "JY_BlessingCardViewModel.generated.h"

class UJY_BlessingData;
class UTexture2D;
struct FJY_BlessingChoiceOption;

/* 축복 3택1 카드 1장의 표시 값 — 서버가 보낸 카드 정보와 DA_JY_BlessingData의 글자 틀로 만든다. 카드마다 인스턴스 1개 */
UCLASS(BlueprintType)
class UJY_BlessingCardViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	/* 카드 정보로 이름·레벨·설명·상황 글자를 만든다 */
	void SetOption(const FJY_BlessingChoiceOption& Option);

	const TSoftObjectPtr<UTexture2D>& GetIcon() const { return Icon; }

private:
	/* 행동 축복 카드 글자 */
	void SetActionOption(const UJY_BlessingData& BlessingData, const FJY_BlessingChoiceOption& Option);

	/* 패시브 카드 글자 */
	void SetPassiveOption(const UJY_BlessingData& BlessingData, const FJY_BlessingChoiceOption& Option);

	/* Duo 카드 글자 */
	void SetDuoOption(const UJY_BlessingData& BlessingData, const FJY_BlessingChoiceOption& Option);

	/* 피해 증가 글자 — 새로 얻으면 "+20%", 레벨업이면 "+20% → +30%" (만분율을 퍼센트로) */
	FText MakeRateText(const UJY_BlessingData& BlessingData, int32 CurrentRate, int32 NextRate, bool bLevelUp) const;

	/* 레벨 글자 — 새로 얻으면 "Lv 1", 레벨업이면 "Lv 1 → 2" */
	FText MakeLevelText(const UJY_BlessingData& BlessingData, int32 CurrentLevel) const;

	/* 교체 카드의 상황 글자 — 사라지는 축복과, 딸려 사라지는 패시브·Duo 이름 */
	FText MakeReplaceStateText(const UJY_BlessingData& BlessingData, const FJY_BlessingChoiceOption& Option) const;

private:
	/* 위젯이 바인딩하는 값 — WBP_JY_BlessingCard의 ViewModel "BlessingCard" (Creation Type = Manual) */

	/* 이름 (예: 불꽃 공격) → NameText */
	UPROPERTY(BlueprintReadOnly, Transient, FieldNotify, Category = "JY|Blessing", meta = (AllowPrivateAccess))
	FText DisplayName;

	/* "Lv 1" 또는 "Lv 1 → 2", Duo는 빈 글자 → LevelText */
	UPROPERTY(BlueprintReadOnly, Transient, FieldNotify, Category = "JY|Blessing", meta = (AllowPrivateAccess))
	FText LevelText;

	/* 한 문장 + 수치 줄 (+ 상태이상 수치 줄) → DescriptionText */
	UPROPERTY(BlueprintReadOnly, Transient, FieldNotify, Category = "JY|Blessing", meta = (AllowPrivateAccess))
	FText Description;

	/* [새 축복]·[레벨 업]·[Duo]·[교체] … → StateText */
	UPROPERTY(BlueprintReadOnly, Transient, FieldNotify, Category = "JY|Blessing", meta = (AllowPrivateAccess))
	FText StateText;

private:
	/* 카드 위젯이 처음 한 번 그리는 아이콘 — 바뀌지 않아 바인딩·알림 없음 */
	TSoftObjectPtr<UTexture2D> Icon;
};
