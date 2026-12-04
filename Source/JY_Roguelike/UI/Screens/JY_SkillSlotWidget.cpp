#include "UI/Screens/JY_SkillSlotWidget.h"
#include "UI/ViewModels/JY_SkillSlotViewModel.h"
#include "View/MVVMView.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Materials/MaterialInstanceDynamic.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_SkillSlotWidget)

/* 칸마다 ViewModel이 따로라 Resolver(클래스당 1개) 대신 Manual — 스킬 바가 칸마다 직접 넣는다 */
// [OwnClient]
void UJY_SkillSlotWidget::SetSlot(UJY_SkillSlotViewModel* InSlotViewModel)
{
	if (SlotViewModel != nullptr)
	{
		SlotViewModel->OnSkillChanged.RemoveAll(this);
	}

	SlotViewModel = InSlotViewModel;
	InSlotViewModel->OnSkillChanged.AddUObject(this, &ThisClass::HandleSkillChanged);
	HandleSkillChanged();

	/* 덮개는 쿨타임이 돌 때만 보인다 */
	bCooldownVisible = true;
	SetCooldownVisible(false);

	ReadyFlashEndTime = 0.0;
	ReadyFlashImage->SetVisibility(ESlateVisibility::Collapsed);

	/* WBP에 ViewModel이 없으면(설정 실수) 바인딩이 안 걸려 키 글자·색이 기본값 그대로 보인다 */
	UMVVMView* View = GetExtension<UMVVMView>();
	if (ensureMsgf(View != nullptr, TEXT("%s: WBP에 ViewModel \"SkillSlot\"(Manual)가 없음"), *GetClass()->GetName()) == false)
		return;

	View->SetViewModelByClass(InSlotViewModel);
}

/* 매 프레임 줄어드는 값이라 바인딩 대신 직접 그린다 — 글자는 보이는 숫자가 바뀔 때만 만든다 */
// [OwnClient]
void UJY_SkillSlotWidget::UpdateCooldown(double WorldTime)
{
	const double Remaining = SlotViewModel->GetCooldownEndTime() - WorldTime;
	const float Duration = SlotViewModel->GetCooldownDuration();
	if (Remaining <= 0.0 || Duration <= 0.0f)
	{
		/* 덮개가 보이다가 꺼지는 순간 = 쿨타임이 방금 끝남 */
		if (bCooldownVisible == true)
		{
			SetCooldownVisible(false);
			ReadyFlashEndTime = WorldTime + ReadyFlashSeconds;
			ReadyFlashImage->SetVisibility(ESlateVisibility::HitTestInvisible);
		}

		UpdateReadyFlash(WorldTime);
		return;
	}

	SetCooldownVisible(true);

	const float RemainingRatio = FMath::Clamp(static_cast<float>(Remaining) / Duration, 0.0f, 1.0f);
	UMaterialInstanceDynamic* CooldownMaterial = CooldownImage->GetDynamicMaterial();
	if (CooldownMaterial != nullptr)
	{
		CooldownMaterial->SetScalarParameterValue(CooldownProgressParameterName, RemainingRatio);
	}

	/* 1초 위는 올림한 정수, 그 아래는 소수 한 자리 — 0.1초 단위로 바뀔 때만 글자를 다시 만든다 */
	const int32 Tenths = Remaining >= 1.0 ? FMath::CeilToInt32(Remaining) * 10 : FMath::CeilToInt32(Remaining * 10.0);
	if (Tenths == DisplayedTenths)
		return;

	DisplayedTenths = Tenths;

	FNumberFormattingOptions NumberFormat;
	NumberFormat.SetMinimumFractionalDigits(Remaining >= 1.0 ? 0 : 1);
	NumberFormat.SetMaximumFractionalDigits(Remaining >= 1.0 ? 0 : 1);
	CooldownText->SetText(FText::AsNumber(Tenths / 10.0f, &NumberFormat));
}

/* Soft 참조라 필요할 때 비동기로 읽힌다 */
// [OwnClient]
void UJY_SkillSlotWidget::HandleSkillChanged()
{
	const bool bHasSkill = SlotViewModel->HasSkill();
	IconImage->SetVisibility(bHasSkill == true ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	if (bHasSkill == true)
	{
		IconImage->SetBrushFromSoftTexture(SlotViewModel->GetIcon());
	}
}

// [OwnClient]
void UJY_SkillSlotWidget::SetCooldownVisible(bool bVisible)
{
	if (bCooldownVisible == bVisible)
		return;

	bCooldownVisible = bVisible;
	DisplayedTenths = INDEX_NONE;

	const ESlateVisibility CooldownVisibility = bVisible == true ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	CooldownImage->SetVisibility(CooldownVisibility);
	CooldownText->SetVisibility(CooldownVisibility);
}

/* 버튼 클릭 번쩍임(UJY_ButtonBase)처럼 코드로 흐리게 한다 — 스킬 바가 이미 매 프레임 부르므로 따로 타이머를 두지 않는다 */
// [OwnClient]
void UJY_SkillSlotWidget::UpdateReadyFlash(double WorldTime)
{
	if (ReadyFlashEndTime <= 0.0)
		return;

	const double Remaining = ReadyFlashEndTime - WorldTime;
	if (Remaining <= 0.0)
	{
		ReadyFlashEndTime = 0.0;
		ReadyFlashImage->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const float RemainingRatio = static_cast<float>(Remaining) / ReadyFlashSeconds;
	ReadyFlashImage->SetRenderOpacity(ReadyFlashOpacity * RemainingRatio);
}
