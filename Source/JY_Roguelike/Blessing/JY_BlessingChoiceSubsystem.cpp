#include "Blessing/JY_BlessingChoiceSubsystem.h"
#include "Blessing/JY_BlessingData.h"
#include "Blessing/JY_OwnedBlessingComponent.h"
#include "Combat/JY_CombatQuerySubsystem.h"
#include "Combat/JY_CombatTypes.h"
#include "Combat/JY_StatusEffectData.h"
#include "Player/JY_PlayerController.h"
#include "System/JY_AssetManager.h"
#include "GameFramework/Pawn.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_BlessingChoiceSubsystem)

bool UJY_BlessingChoiceSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const //override
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

// [Server]
void UJY_BlessingChoiceSubsystem::OfferBlessings(AJY_PlayerController* PlayerController, const FGameplayTag& ElementTag)
{
	if (IsChoosing() == true)
		return;

	APawn* Pawn = PlayerController->GetPawn();
	const UJY_OwnedBlessingComponent* OwnedBlessingComponent = Pawn != nullptr ? Pawn->FindComponentByClass<UJY_OwnedBlessingComponent>() : nullptr;
	if (OwnedBlessingComponent == nullptr)
		return;

	TArray<FJY_BlessingChoiceOption> Options;
	BuildOptions(*OwnedBlessingComponent, *Pawn, ElementTag, Options);

	/* 그 계열을 전부 최대 레벨로 가졌으면 낼 카드가 없다 */
	if (Options.IsEmpty() == true)
		return;

	PendingOptions = Options;
	PendingPlayerController = PlayerController;
	PlayerController->Client_ShowBlessingChoice(Options);
}

// [Server]
bool UJY_BlessingChoiceSubsystem::HasBlessingToOffer(const AJY_PlayerController* PlayerController, const FGameplayTag& ElementTag) const
{
	APawn* Pawn = PlayerController->GetPawn();
	const UJY_OwnedBlessingComponent* OwnedBlessingComponent = Pawn != nullptr ? Pawn->FindComponentByClass<UJY_OwnedBlessingComponent>() : nullptr;
	if (OwnedBlessingComponent == nullptr)
		return false;

	TArray<FJY_BlessingChoiceOption> Options;
	BuildOptions(*OwnedBlessingComponent, *Pawn, ElementTag, OUT Options);
	return Options.IsEmpty() == false;
}

/* 클라는 번호만 보낸다 — 어떤 축복인지는 서버가 뽑아 둔 카드에서 꺼낸다. 고른 뒤 비우므로 같은 요청이 또 와도 꺼낼 카드가 없다 */
// [Server]
void UJY_BlessingChoiceSubsystem::ChooseBlessing(AJY_PlayerController* PlayerController, int32 OptionIndex)
{
	if (PendingPlayerController != PlayerController || PendingOptions.IsValidIndex(OptionIndex) == false)
		return;

	const FJY_BlessingChoiceOption Option = PendingOptions[OptionIndex];
	PendingOptions.Reset();
	PendingPlayerController = nullptr;

	const APawn* Pawn = PlayerController->GetPawn();
	UJY_OwnedBlessingComponent* OwnedBlessingComponent = Pawn != nullptr ? Pawn->FindComponentByClass<UJY_OwnedBlessingComponent>() : nullptr;
	if (OwnedBlessingComponent == nullptr)
		return;

	switch (Option.Kind)
	{
	case EJY_BlessingKind::Action:
		OwnedBlessingComponent->AddBlessing(Option.ElementTag, Option.ActionTag);
		break;
	case EJY_BlessingKind::Passive:
		OwnedBlessingComponent->AddPassiveBlessing(Option.ElementTag);
		break;
	case EJY_BlessingKind::Duo:
		OwnedBlessingComponent->AddDuoBlessing(Option.DuoTag);
		break;
	}

	OnBlessingChosen.Broadcast(PlayerController);
}

/* Duo는 조건이 될 때 무작위에 맡기면 거의 못 보므로 한 칸을 먼저 잡아 둔다 (U27). 후보가 모자라면 있는 만큼만 낸다 */
// [Server]
void UJY_BlessingChoiceSubsystem::BuildOptions(const UJY_OwnedBlessingComponent& OwnedBlessingComponent, APawn& Pawn, const FGameplayTag& ElementTag, TArray<FJY_BlessingChoiceOption>& OutOptions) const
{
	TArray<FJY_BlessingChoiceOption> DuoCandidates;
	AppendDuoCandidates(OwnedBlessingComponent, ElementTag, DuoCandidates);

	TArray<FJY_BlessingChoiceOption> Candidates;
	AppendActionCandidates(OwnedBlessingComponent, Pawn, ElementTag, Candidates);
	AppendPassiveCandidate(OwnedBlessingComponent, ElementTag, Candidates);

	const int32 DuoCount = DuoCandidates.IsEmpty() == false ? 1 : 0;
	const int32 RandomCount = FMath::Min(OptionCount - DuoCount, Candidates.Num());
	for (int32 Index = 0; Index < RandomCount; ++Index)
	{
		const int32 CandidateIndex = FMath::RandRange(0, Candidates.Num() - 1);
		OutOptions.Add(Candidates[CandidateIndex]);
		Candidates.RemoveAtSwap(CandidateIndex);
	}

	if (DuoCount > 0)
	{
		const int32 DuoIndex = FMath::RandRange(0, DuoCandidates.Num() - 1);
		OutOptions.Add(DuoCandidates[DuoIndex]);
	}
}

// [Server]
void UJY_BlessingChoiceSubsystem::AppendActionCandidates(const UJY_OwnedBlessingComponent& OwnedBlessingComponent, APawn& Pawn, const FGameplayTag& ElementTag, TArray<FJY_BlessingChoiceOption>& OutCandidates) const
{
	const UJY_BlessingData* BlessingData = UJY_AssetManager::Get().GetBlessingData();
	const UJY_StatusEffectData* StatusEffectData = UJY_AssetManager::Get().GetStatusEffectData();
	const UJY_CombatQuerySubsystem* CombatQuery = GetWorld()->GetSubsystem<UJY_CombatQuerySubsystem>();
	const TArray<FJY_OwnedBlessing>& OwnedBlessings = OwnedBlessingComponent.GetOwnedBlessings();

	for (const FJY_BlessingEntry& BlessingEntry : BlessingData->Blessings)
	{
		if (BlessingEntry.ElementTag != ElementTag)
			continue;

		FJY_BlessingChoiceOption Option;
		Option.Kind = EJY_BlessingKind::Action;
		Option.ElementTag = ElementTag;
		Option.ActionTag = BlessingEntry.ActionTag;

		auto IsSameAction = [&BlessingEntry](const FJY_OwnedBlessing& OwnedBlessing)
		{
			return OwnedBlessing.ActionTag == BlessingEntry.ActionTag;
		};
		const FJY_OwnedBlessing* OwnedBlessing = OwnedBlessings.FindByPredicate(IsSameAction);
		if (OwnedBlessing != nullptr && OwnedBlessing->ElementTag == ElementTag)
		{
			if (OwnedBlessing->Level >= BlessingEntry.Levels.Num())
				continue;

			Option.CurrentLevel = OwnedBlessing->Level;
		}
		else if (OwnedBlessing != nullptr)
		{
			FillReplacedInfo(OwnedBlessingComponent, OwnedBlessing->ElementTag, OwnedBlessing->Level, Option);
		}

		/* 카드에 보이는 틱 피해가 실제 들어가는 값과 같게, 타격 때와 같은 계산을 쓴다 (Mass 적 기준 수치) */
		const FJY_StatusEffectEntry* StatusEffectEntry = BlessingEntry.StatusTag.IsValid() == true ? StatusEffectData->FindStatusEffect(BlessingEntry.StatusTag) : nullptr;
		if (StatusEffectEntry != nullptr)
		{
			FJY_HitPayload HitPayload;
			HitPayload.Instigator = &Pawn;
			HitPayload.DamageType = EJY_DamageType::Strike;
			HitPayload.ElementTag = ElementTag;
			Option.StatusTickDamage = CombatQuery->ComputeStatusTickDamage(HitPayload, StatusEffectEntry->MassTickDamage);
		}

		OutCandidates.Add(Option);
	}
}

/* 패시브는 그 계열 행동 축복을 가진 뒤에만 나온다 (U22) */
// [Server]
void UJY_BlessingChoiceSubsystem::AppendPassiveCandidate(const UJY_OwnedBlessingComponent& OwnedBlessingComponent, const FGameplayTag& ElementTag, TArray<FJY_BlessingChoiceOption>& OutCandidates) const
{
	const UJY_BlessingData* BlessingData = UJY_AssetManager::Get().GetBlessingData();
	const FJY_PassiveBlessingEntry* PassiveEntry = BlessingData->FindPassive(ElementTag);
	if (PassiveEntry == nullptr)
		return;

	auto IsSameElement = [&ElementTag](const FJY_OwnedBlessing& OwnedBlessing)
	{
		return OwnedBlessing.ElementTag == ElementTag;
	};
	if (OwnedBlessingComponent.GetOwnedBlessings().ContainsByPredicate(IsSameElement) == false)
		return;

	FJY_BlessingChoiceOption Option;
	Option.Kind = EJY_BlessingKind::Passive;
	Option.ElementTag = ElementTag;

	auto IsSamePassive = [&ElementTag](const FJY_OwnedPassiveBlessing& OwnedPassiveBlessing)
	{
		return OwnedPassiveBlessing.ElementTag == ElementTag;
	};
	const FJY_OwnedPassiveBlessing* OwnedPassiveBlessing = OwnedBlessingComponent.GetOwnedPassiveBlessings().FindByPredicate(IsSamePassive);
	if (OwnedPassiveBlessing != nullptr)
	{
		if (OwnedPassiveBlessing->Level >= PassiveEntry->Levels.Num())
			return;

		Option.CurrentLevel = OwnedPassiveBlessing->Level;
	}

	OutCandidates.Add(Option);
}

/* 필요한 계열마다 행동 축복을 하나씩 가져야 조건이 된다 — 얻을 때의 검사(AddDuoBlessing)와 같은 조건 */
// [Server]
void UJY_BlessingChoiceSubsystem::AppendDuoCandidates(const UJY_OwnedBlessingComponent& OwnedBlessingComponent, const FGameplayTag& ElementTag, TArray<FJY_BlessingChoiceOption>& OutCandidates) const
{
	const UJY_BlessingData* BlessingData = UJY_AssetManager::Get().GetBlessingData();
	const TArray<FJY_OwnedBlessing>& OwnedBlessings = OwnedBlessingComponent.GetOwnedBlessings();

	FGameplayTagContainer OwnedElementTags;
	for (const FJY_OwnedBlessing& OwnedBlessing : OwnedBlessings)
	{
		OwnedElementTags.AddTag(OwnedBlessing.ElementTag);
	}

	for (const FJY_DuoBlessingEntry& DuoEntry : BlessingData->Duos)
	{
		if (DuoEntry.RequiredElementTags.HasTagExact(ElementTag) == false)
			continue;

		if (OwnedBlessingComponent.GetOwnedDuoTags().HasTagExact(DuoEntry.DuoTag) == true)
			continue;

		if (OwnedElementTags.HasAllExact(DuoEntry.RequiredElementTags) == false)
			continue;

		FJY_BlessingChoiceOption Option;
		Option.Kind = EJY_BlessingKind::Duo;
		Option.DuoTag = DuoEntry.DuoTag;
		OutCandidates.Add(Option);
	}
}

/* 교체하면 그 행동에 붙어 있던 계열이 하나 줄어든다. 그 계열 행동 축복이 0개가 되면 그 계열 패시브와 그 계열이 필요한 Duo도 사라진다 (U23) — 카드에 미리 알린다 */
// [Server]
void UJY_BlessingChoiceSubsystem::FillReplacedInfo(const UJY_OwnedBlessingComponent& OwnedBlessingComponent, const FGameplayTag& ReplacedElementTag, int32 ReplacedLevel, FJY_BlessingChoiceOption& OutOption) const
{
	OutOption.ReplacedElementTag = ReplacedElementTag;
	OutOption.ReplacedLevel = ReplacedLevel;

	int32 ReplacedElementCount = 0;
	for (const FJY_OwnedBlessing& OwnedBlessing : OwnedBlessingComponent.GetOwnedBlessings())
	{
		if (OwnedBlessing.ElementTag == ReplacedElementTag)
		{
			++ReplacedElementCount;
		}
	}

	/* 교체되는 것 말고도 그 계열 행동 축복이 남으면 딸려 사라지는 것이 없다 */
	if (ReplacedElementCount > 1)
		return;

	auto IsSamePassive = [&ReplacedElementTag](const FJY_OwnedPassiveBlessing& OwnedPassiveBlessing)
	{
		return OwnedPassiveBlessing.ElementTag == ReplacedElementTag;
	};
	OutOption.bRemovesPassive = OwnedBlessingComponent.GetOwnedPassiveBlessings().ContainsByPredicate(IsSamePassive);

	const UJY_BlessingData* BlessingData = UJY_AssetManager::Get().GetBlessingData();
	for (const FGameplayTag& DuoTag : OwnedBlessingComponent.GetOwnedDuoTags())
	{
		const FJY_DuoBlessingEntry* DuoEntry = BlessingData->FindDuo(DuoTag);
		if (DuoEntry != nullptr && DuoEntry->RequiredElementTags.HasTagExact(ReplacedElementTag) == true)
		{
			OutOption.RemovedDuoTags.AddTag(DuoTag);
		}
	}
}
