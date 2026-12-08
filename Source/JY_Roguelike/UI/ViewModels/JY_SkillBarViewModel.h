#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "GameplayAbilitySpecHandle.h"
#include "GameplayTagContainer.h"
#include "JY_SkillBarViewModel.generated.h"

class UJY_AbilitySystemComponent;
class UJY_OwnedBlessingComponent;
class UJY_SkillSlotViewModel;

/* 칸 하나가 지금 가리키는 스킬 */
struct FJY_SkillBarSlotState
{
	FGameplayTag SkillTag;

	FGameplayAbilitySpecHandle AbilityHandle;

	FGameplayTagContainer CooldownTags;
};

/* HUD 스킬 바 — 슬롯 스킬·쿨타임·축복 계열을 칸마다 화면용 값으로 가공. 칸마다 UJY_SkillSlotViewModel 1개를 소유 */
UCLASS(BlueprintType)
class UJY_SkillBarViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	/* ASC의 스킬 목록·쿨타임 변화 구독 + 현재 값으로 한 번 갱신 */
	void BindAbilitySystem(UJY_AbilitySystemComponent* InAbilitySystemComponent);

	/* ASC·축복 구독 해제 */
	void UnbindAbilitySystem();

	/* 매 프레임 — 캐릭터가 바뀌었으면 축복을 다시 구독하고, 칸마다 지금 쓸 수 있는지 다시 본다 */
	void Update();

	/* 칸 ViewModel들 (슬롯 순서) — 스킬 바 위젯이 칸 위젯마다 하나씩 넣는다 */
	const TArray<TObjectPtr<UJY_SkillSlotViewModel>>& GetSlots();

private:
	/* 스킬 데이터의 슬롯 수만큼 칸 ViewModel 만들기 (처음 한 번) */
	void EnsureSlots();

	/* 칸마다 지금 들어 있는 스킬을 ASC에서 다시 찾는다 */
	void RefreshSkills();

	/* 칸마다 남은 쿨타임을 ASC에서 다시 읽는다 */
	void RefreshCooldowns();

	/* 칸마다 스킬에 붙은 축복의 계열 색을 다시 정한다 */
	void RefreshBorderColors();

	/* 칸마다 지금 쓸 수 있는지에 따라 아이콘 색을 정한다 */
	void RefreshIconTints();

	void HandleCooldownTagChanged(const FGameplayTag CooldownTag, int32 NewCount);

	/* 축복 구독을 이 컴포넌트로 바꾼다 (nullptr = 해제) */
	void BindOwnedBlessings(UJY_OwnedBlessingComponent* InOwnedBlessingComponent);

private:
	/* 델리게이트 */

	FDelegateHandle AbilitiesChangedHandle;

	FDelegateHandle CooldownTagChangedHandle;

	FDelegateHandle GEDurationChangedHandle;

	FDelegateHandle BlessingsChangedHandle;

private:
	/* 설정값 — 지금은 C++ 기본값을 그대로 쓴다 */

	/* 지금 못 쓰는 스킬의 아이콘 색 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill")
	FLinearColor BlockedIconTint = FLinearColor(0.3f, 0.3f, 0.3f, 1.0f);

	/* 축복이 없는 스킬의 테두리 색 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Skill")
	FLinearColor PlainBorderColor = FLinearColor(0.5f, 0.5f, 0.5f, 1.0f);

private:
	/* 칸마다 하나 — 스킬 바 위젯이 같은 ViewModel을 계속 본다 */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UJY_SkillSlotViewModel>> Slots;

	/* Slots와 같은 순서 */
	TArray<FJY_SkillBarSlotState> SlotStates;

	/* 구독 중인 ASC — PlayerState가 소유하므로 약한 참조 */
	TWeakObjectPtr<UJY_AbilitySystemComponent> AbilitySystemComponent;

	/* 구독 중인 축복 컴포넌트 — 캐릭터가 소유하므로 약한 참조 */
	TWeakObjectPtr<UJY_OwnedBlessingComponent> OwnedBlessingComponent;
};
