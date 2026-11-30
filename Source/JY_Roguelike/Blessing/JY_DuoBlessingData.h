#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "JY_DuoBlessingData.generated.h"

/* Duo 축복 1개 — 두 계열을 하나씩 가지면 열리고, 조건 상태이상에 걸린 적에게 대상 계열 피해가 는다 */
USTRUCT(BlueprintType)
struct FJY_DuoBlessingEntry
{
	GENERATED_BODY()

	/* 이 줄의 이름표 (Blessing.Duo.FireFrost 등) — 가진 쪽은 이 태그만 든다 */
	UPROPERTY(EditDefaultsOnly, Meta = (Categories = "Blessing.Duo"))
	FGameplayTag DuoTag;

	/* 행동 축복을 하나씩 가져야 하는 두 계열 — 하나라도 0개가 되면 이 Duo도 사라진다 */
	UPROPERTY(EditDefaultsOnly, Meta = (Categories = "Element"))
	FGameplayTagContainer RequiredElementTags;

	/* 맞는 적이 걸려 있어야 하는 상태이상 */
	UPROPERTY(EditDefaultsOnly, Meta = (Categories = "Status.Effect"))
	FGameplayTag ConditionStatusTag;

	/* 피해가 늘어나는 공격의 계열 */
	UPROPERTY(EditDefaultsOnly, Meta = (Categories = "Element"))
	FGameplayTag TargetElementTag;

	/* 피해 증가 (만분율, 3000 = +30%) */
	UPROPERTY(EditDefaultsOnly, Meta = (ClampMin = "0"))
	int32 IncreaseRate = 0;
};

/* 모든 Duo 축복 (DA_JY_DuoBlessingData) */
UCLASS(BlueprintType, Const)
class UJY_DuoBlessingData : public UDataAsset
{
	GENERATED_BODY()

public:
	/* 태그로 Duo 줄 찾기. 없으면 nullptr */
	const FJY_DuoBlessingEntry* FindDuo(const FGameplayTag& DuoTag) const;

public:
	/* 설정값 — DA_JY_DuoBlessingData */

	/* Duo 축복 목록 */
	UPROPERTY(EditDefaultsOnly, Category = "Blessing", Meta = (TitleProperty = "DuoTag"))
	TArray<FJY_DuoBlessingEntry> Duos;
};
