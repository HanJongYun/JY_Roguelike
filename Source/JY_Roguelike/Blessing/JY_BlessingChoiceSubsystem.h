#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "Blessing/JY_BlessingChoiceTypes.h"
#include "JY_BlessingChoiceSubsystem.generated.h"

class AJY_PlayerController;
class APawn;
class UJY_OwnedBlessingComponent;

/* 카드를 골라 가진 축복에 넣음 (서버) */
DECLARE_MULTICAST_DELEGATE_OneParam(FJY_OnBlessingChosen, AJY_PlayerController* /*PlayerController*/);

/* 축복 3택1 — 그 계열 카드를 뽑아 조종 클라에 보내고, 고른 번호의 카드를 가진 축복에 넣는다 (서버) */
UCLASS()
class UJY_BlessingChoiceSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

public:
	/* [Server] 이 계열 카드를 뽑아 그 플레이어 화면에 띄운다 — 낼 카드가 없거나 이미 고르는 중이면 아무것도 안 함 */
	void OfferBlessings(AJY_PlayerController* PlayerController, const FGameplayTag& ElementTag);

	/* [Server] 뽑아 둔 카드 중 이 번호를 가진 축복에 넣고 뽑아 둔 카드를 비운다 */
	void ChooseBlessing(AJY_PlayerController* PlayerController, int32 OptionIndex);

	/* [Server] 카드를 내고 아직 고르지 않았는지 */
	bool IsChoosing() const { return PendingOptions.IsEmpty() == false; }

	/* [Server] 이 계열로 낼 카드가 하나라도 있는지 */
	bool HasBlessingToOffer(const AJY_PlayerController* PlayerController, const FGameplayTag& ElementTag) const;

	/* 카드를 골라 가진 축복에 넣음 */
	FJY_OnBlessingChosen OnBlessingChosen;

private:
	/* 낼 카드 뽑기 — 그 계열 행동·패시브에서 무작위, Duo 조건이 되면 한 칸은 Duo */
	void BuildOptions(const UJY_OwnedBlessingComponent& OwnedBlessingComponent, APawn& Pawn, const FGameplayTag& ElementTag, TArray<FJY_BlessingChoiceOption>& OutOptions) const;

	/* 그 계열의 행동 축복 카드를 후보에 더한다 — 최대 레벨은 빼고, 다른 계열이 붙은 행동은 교체 카드로 */
	void AppendActionCandidates(const UJY_OwnedBlessingComponent& OwnedBlessingComponent, APawn& Pawn, const FGameplayTag& ElementTag, TArray<FJY_BlessingChoiceOption>& OutCandidates) const;

	/* 그 계열의 패시브 카드를 후보에 더한다 — 그 계열 행동 축복이 있고 최대 레벨이 아닐 때만 */
	void AppendPassiveCandidate(const UJY_OwnedBlessingComponent& OwnedBlessingComponent, const FGameplayTag& ElementTag, TArray<FJY_BlessingChoiceOption>& OutCandidates) const;

	/* 그 계열이 들어가고 조건이 된 Duo 카드를 후보에 더한다 — 이미 가진 Duo는 뺀다 */
	void AppendDuoCandidates(const UJY_OwnedBlessingComponent& OwnedBlessingComponent, const FGameplayTag& ElementTag, TArray<FJY_BlessingChoiceOption>& OutCandidates) const;

	/* 교체 카드에 사라지는 것 적기 — 교체되는 축복, 딸려 사라지는 패시브·Duo */
	void FillReplacedInfo(const UJY_OwnedBlessingComponent& OwnedBlessingComponent, const FGameplayTag& ReplacedElementTag, int32 ReplacedLevel, FJY_BlessingChoiceOption& OutOption) const;

private:
	/* 설정값 */

	/* 한 번에 내는 카드 수 */
	static constexpr int32 OptionCount = 3;

private:
	/* 뽑아 둔 카드 — 고르면 비운다. 비어 있으면 고르는 중이 아니다 */
	UPROPERTY(Transient)
	TArray<FJY_BlessingChoiceOption> PendingOptions;

	/* 뽑아 둔 카드를 받은 플레이어 */
	TWeakObjectPtr<AJY_PlayerController> PendingPlayerController;
};
