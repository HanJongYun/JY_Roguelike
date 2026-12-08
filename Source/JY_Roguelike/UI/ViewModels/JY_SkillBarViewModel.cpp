#include "UI/ViewModels/JY_SkillBarViewModel.h"
#include "UI/ViewModels/JY_SkillSlotViewModel.h"
#include "AbilitySystem/JY_AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "Blessing/JY_BlessingData.h"
#include "Blessing/JY_OwnedBlessingComponent.h"
#include "Skill/JY_SkillData.h"
#include "System/JY_AssetManager.h"
#include "System/JY_GameplayTags.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_SkillBarViewModel)

/*
 * 슬롯 배치(UJY_SkillLoadoutComponent)는 서버에만 있다 — 클라는 ASC로 복제돼 오는 스펙의 입력·스킬 태그로 칸을 찾는다.
 * 쿨타임은 뿌리 태그 하나로 듣는다 — 하위 태그 수가 바뀌면 부모 태그도 알린다 (GameplayTagCountContainer)
 */
// [OwnClient]
void UJY_SkillBarViewModel::BindAbilitySystem(UJY_AbilitySystemComponent* InAbilitySystemComponent)
{
	/* 같은 ASC로 두 번 불리면 구독이 두 겹이 되므로 먼저 끊고 다시 건다 */
	UnbindAbilitySystem();

	AbilitySystemComponent = InAbilitySystemComponent;
	if (InAbilitySystemComponent == nullptr)
		return;

	AbilitiesChangedHandle = InAbilitySystemComponent->OnAbilitiesReplicated.AddUObject(this, &ThisClass::RefreshSkills);

	FOnGameplayEffectTagCountChanged& CooldownTagEvent = InAbilitySystemComponent->RegisterGameplayTagEvent(JYGameplayTags::Cooldown, EGameplayTagEventType::AnyCountChange);
	CooldownTagChangedHandle = CooldownTagEvent.AddUObject(this, &ThisClass::HandleCooldownTagChanged);

	/* 쿨타임이 줄면 태그 수는 그대로라 위 이벤트가 안 온다 — 남은 시간 변화는 따로 듣는다 */
	GEDurationChangedHandle = InAbilitySystemComponent->OnGEDurationChanged.AddUObject(this, &ThisClass::RefreshCooldowns);

	/* 구독은 "다음 변화"부터라 이미 복제돼 온 지금 값은 직접 한 번 채운다 */
	RefreshSkills();
}

// [OwnClient]
void UJY_SkillBarViewModel::UnbindAbilitySystem()
{
	UJY_AbilitySystemComponent* OldAbilitySystemComponent = AbilitySystemComponent.Get();
	if (OldAbilitySystemComponent != nullptr)
	{
		OldAbilitySystemComponent->OnAbilitiesReplicated.Remove(AbilitiesChangedHandle);

		FOnGameplayEffectTagCountChanged& CooldownTagEvent = OldAbilitySystemComponent->RegisterGameplayTagEvent(JYGameplayTags::Cooldown, EGameplayTagEventType::AnyCountChange);
		CooldownTagEvent.Remove(CooldownTagChangedHandle);

		OldAbilitySystemComponent->OnGEDurationChanged.Remove(GEDurationChangedHandle);
	}

	AbilitiesChangedHandle.Reset();
	CooldownTagChangedHandle.Reset();
	GEDurationChangedHandle.Reset();
	AbilitySystemComponent.Reset();

	BindOwnedBlessings(nullptr);
}

/*
 * 축복 컴포넌트는 캐릭터에 있고 캐릭터는 ASC보다 늦게 연결된다 — 연결을 알리는 신호가 없어 여기서 바뀌었는지만 본다.
 * 끊기 구간(몽타주 재생 위치)도 바뀔 때 신호가 없어 쓸 수 있는지는 매 프레임 다시 묻는다
 */
// [OwnClient]
void UJY_SkillBarViewModel::Update()
{
	const UJY_AbilitySystemComponent* ASC = AbilitySystemComponent.Get();
	if (ASC == nullptr)
		return;

	const AActor* AvatarActor = ASC->GetAvatarActor();
	UJY_OwnedBlessingComponent* AvatarBlessingComponent = AvatarActor != nullptr ? AvatarActor->FindComponentByClass<UJY_OwnedBlessingComponent>() : nullptr;
	if (AvatarBlessingComponent != OwnedBlessingComponent.Get())
	{
		BindOwnedBlessings(AvatarBlessingComponent);
	}

	RefreshIconTints();
}

// [OwnClient]
const TArray<TObjectPtr<UJY_SkillSlotViewModel>>& UJY_SkillBarViewModel::GetSlots()
{
	EnsureSlots();
	return Slots;
}

/* 스킬 바 위젯이 ASC 연결보다 먼저 만들어질 수 있어 칸은 스킬 데이터만으로 만든다 */
// [OwnClient]
void UJY_SkillBarViewModel::EnsureSlots()
{
	if (Slots.IsEmpty() == false)
		return;

	const UJY_SkillData* SkillData = UJY_AssetManager::Get().GetSkillData();
	const int32 SlotCount = SkillData->SlotInputTags.Num();
	SlotStates.SetNum(SlotCount);
	for (int32 SlotIndex = 0; SlotIndex < SlotCount; ++SlotIndex)
	{
		UJY_SkillSlotViewModel* SlotViewModel = NewObject<UJY_SkillSlotViewModel>(this);

		/* 키 설정 화면이 생기면 입력 매핑에서 읽는다 — 지금은 슬롯 순서가 숫자 키 순서다 */
		SlotViewModel->SetKeyText(FText::AsNumber(SlotIndex + 1));
		SlotViewModel->SetBorderColor(PlainBorderColor);
		Slots.Add(SlotViewModel);
	}
}

// [OwnClient]
void UJY_SkillBarViewModel::RefreshSkills()
{
	EnsureSlots();

	const UJY_AbilitySystemComponent* ASC = AbilitySystemComponent.Get();
	if (ASC == nullptr)
		return;

	const UJY_SkillData* SkillData = UJY_AssetManager::Get().GetSkillData();
	const FGameplayTagContainer SkillRootTags(JYGameplayTags::Skill);
	const TArray<FGameplayAbilitySpec>& AbilitySpecs = ASC->GetActivatableAbilities();
	for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
	{
		const FGameplayTag& SlotInputTag = SkillData->SlotInputTags[SlotIndex];
		auto HasSlotInputTag = [&SlotInputTag](const FGameplayAbilitySpec& AbilitySpec)
		{
			return AbilitySpec.GetDynamicSpecSourceTags().HasTagExact(SlotInputTag);
		};
		const FGameplayAbilitySpec* SlotSpec = AbilitySpecs.FindByPredicate(HasSlotInputTag);

		FJY_SkillBarSlotState& SlotState = SlotStates[SlotIndex];
		SlotState = FJY_SkillBarSlotState();

		const FJY_SkillEntry* SkillEntry = nullptr;
		if (SlotSpec != nullptr)
		{
			const FGameplayTagContainer SkillTags = SlotSpec->GetDynamicSpecSourceTags().Filter(SkillRootTags);
			SkillEntry = SkillData->FindSkill(SkillTags.First());
		}

		if (SkillEntry != nullptr)
		{
			SlotState.SkillTag = SkillEntry->SkillTag;
			SlotState.AbilityHandle = SlotSpec->Handle;
			SlotState.CooldownTags = SkillEntry->CooldownTags;
		}

		Slots[SlotIndex]->SetSkill(SkillEntry);
	}

	RefreshCooldowns();
	RefreshBorderColors();
}

/* 쿨타임이 걸리거나 끝날 때(태그 수 변화), 길이가 바뀔 때(OnGEDurationChanged) 불린다 */
// [OwnClient]
void UJY_SkillBarViewModel::RefreshCooldowns()
{
	const UJY_AbilitySystemComponent* ASC = AbilitySystemComponent.Get();
	if (ASC == nullptr)
		return;

	const double WorldTime = ASC->GetWorld()->GetTimeSeconds();
	for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
	{
		const FGameplayTagContainer& CooldownTags = SlotStates[SlotIndex].CooldownTags;
		float LongestRemaining = 0.0f;
		float LongestDuration = 0.0f;
		if (CooldownTags.IsEmpty() == false)
		{
			const FGameplayEffectQuery CooldownQuery = FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(CooldownTags);
			const TArray<TPair<float, float>> RemainingAndDurations = ASC->GetActiveEffectsTimeRemainingAndDuration(CooldownQuery);
			for (const TPair<float, float>& RemainingAndDuration : RemainingAndDurations)
			{
				if (RemainingAndDuration.Key > LongestRemaining)
				{
					LongestRemaining = RemainingAndDuration.Key;
					LongestDuration = RemainingAndDuration.Value;
				}
			}
		}

		const double CooldownEndTime = LongestRemaining > 0.0f ? WorldTime + LongestRemaining : 0.0;
		Slots[SlotIndex]->SetCooldown(CooldownEndTime, LongestDuration);
	}
}

/* 축복의 행동 태그는 스킬 태그와 같은 태그를 쓴다 (FJY_SkillEntry::SkillTag) */
// [OwnClient]
void UJY_SkillBarViewModel::RefreshBorderColors()
{
	const UJY_OwnedBlessingComponent* BlessingComponent = OwnedBlessingComponent.Get();
	const UJY_BlessingData* BlessingData = UJY_AssetManager::Get().GetBlessingData();
	for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
	{
		const FGameplayTag& SkillTag = SlotStates[SlotIndex].SkillTag;
		const FJY_BlessingEntry* Blessing = BlessingComponent != nullptr && SkillTag.IsValid() == true ? BlessingComponent->FindActionBlessing(SkillTag) : nullptr;
		const FLinearColor BorderColor = Blessing != nullptr ? BlessingData->GetElementColor(Blessing->ElementTag) : PlainBorderColor;
		Slots[SlotIndex]->SetBorderColor(BorderColor);
	}
}

/*
 * 쿨타임만으로 못 쓰는 칸은 어둡게 하지 않는다 — 그건 쿨타임 덮개가 보여 준다.
 * 판정은 엔진 발동 경로와 같은 대상(인스턴스가 있으면 인스턴스)에 묻는다 (AbilitySystemComponent_Abilities.cpp InternalTryActivateAbility)
 */
// [OwnClient]
void UJY_SkillBarViewModel::RefreshIconTints()
{
	const UJY_AbilitySystemComponent* ASC = AbilitySystemComponent.Get();
	const FGameplayAbilityActorInfo* ActorInfo = ASC->AbilityActorInfo.Get();
	for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
	{
		const FGameplayAbilitySpecHandle AbilityHandle = SlotStates[SlotIndex].AbilityHandle;
		const FGameplayAbilitySpec* AbilitySpec = ASC->FindAbilitySpecFromHandle(AbilityHandle);
		bool bBlocked = false;
		if (AbilitySpec != nullptr && ActorInfo != nullptr && ActorInfo->AvatarActor.IsValid() == true)
		{
			const UGameplayAbility* AbilityInstance = AbilitySpec->GetPrimaryInstance();
			const UGameplayAbility* AbilitySource = AbilityInstance != nullptr ? AbilityInstance : AbilitySpec->Ability.Get();
			const bool bCanActivate = AbilitySource->CanActivateAbility(AbilityHandle, ActorInfo);
			bBlocked = bCanActivate == false && AbilitySource->CheckCooldown(AbilityHandle, ActorInfo) == true;
		}

		Slots[SlotIndex]->SetIconTint(bBlocked == true ? BlockedIconTint : FLinearColor::White);
	}
}

// [OwnClient]
void UJY_SkillBarViewModel::HandleCooldownTagChanged(const FGameplayTag CooldownTag, int32 NewCount)
{
	RefreshCooldowns();
}

// [OwnClient]
void UJY_SkillBarViewModel::BindOwnedBlessings(UJY_OwnedBlessingComponent* InOwnedBlessingComponent)
{
	UJY_OwnedBlessingComponent* OldOwnedBlessingComponent = OwnedBlessingComponent.Get();
	if (OldOwnedBlessingComponent != nullptr)
	{
		OldOwnedBlessingComponent->OnOwnedBlessingsChanged.Remove(BlessingsChangedHandle);
	}

	BlessingsChangedHandle.Reset();
	OwnedBlessingComponent = InOwnedBlessingComponent;
	if (InOwnedBlessingComponent != nullptr)
	{
		BlessingsChangedHandle = InOwnedBlessingComponent->OnOwnedBlessingsChanged.AddUObject(this, &ThisClass::RefreshBorderColors);
	}

	RefreshBorderColors();
}
