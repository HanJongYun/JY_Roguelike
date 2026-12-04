#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "JY_SkillSlotWidget.generated.h"

class UImage;
class UTextBlock;
class UJY_SkillSlotViewModel;

/* HUD 스킬 칸 하나 — 아이콘·키·쿨타임 덮개·남은 시간·준비 완료 반짝임 */
UCLASS(Abstract, Blueprintable, meta = (DisableNativeTick))
class UJY_SkillSlotWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/* 이 칸의 ViewModel 지정 */
	void SetSlot(UJY_SkillSlotViewModel* InSlotViewModel);

	/* 쿨타임 덮개와 남은 시간을 지금 시각에 맞춘다 — 스킬 바가 매 프레임 부른다 */
	void UpdateCooldown(double WorldTime);

private:
	/* 칸의 스킬이 바뀜 → 아이콘 다시 그리기 */
	void HandleSkillChanged();

	void SetCooldownVisible(bool bVisible);

	/* 반짝임을 지금 시각에 맞춰 흐리게 하고, 다 되면 끈다 */
	void UpdateReadyFlash(double WorldTime);

protected:
	/* WBP_JY_SkillSlot 안의 같은 이름 위젯과 연결 (BindWidget) */

	/* 스킬 아이콘 — WBP 바인딩이 색을 바꿔서 BlueprintReadOnly 필요 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> IconImage;

	/* 쿨타임 덮개 — 재질(M_JY_UI_SkillCooldown)의 Progress가 남은 비율 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> CooldownImage;

	/* 남은 시간 글자 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> CooldownText;

	/* 쿨타임이 끝날 때 잠깐 켜졌다 흐려지는 밝은 덮개 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> ReadyFlashImage;

private:
	/* 설정값 — WBP_JY_SkillSlot의 Class Defaults에서 수정 */

	/* 덮개 재질에서 남은 비율(0~1)을 받는 파라미터 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill")
	FName CooldownProgressParameterName = TEXT("Progress");

	/* 준비 완료 반짝임이 사라지기까지 걸리는 시간(초) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill")
	float ReadyFlashSeconds = 0.35f;

	/* 반짝임이 켜지는 순간의 불투명도 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill")
	float ReadyFlashOpacity = 0.8f;

private:
	UPROPERTY(Transient)
	TObjectPtr<UJY_SkillSlotViewModel> SlotViewModel;

	bool bCooldownVisible = false;

	/* 반짝임이 끝나는 시각(월드 시간). 0 = 반짝이는 중 아님 */
	double ReadyFlashEndTime = 0.0;

	/* 마지막으로 글자를 만든 남은 시간 (0.1초 단위, -1 = 아직 없음) */
	int32 DisplayedTenths = INDEX_NONE;
};
