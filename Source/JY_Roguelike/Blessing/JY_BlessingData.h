#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "JY_BlessingData.generated.h"

/* 행동 축복 한 레벨의 수치 */
USTRUCT(BlueprintType)
struct FJY_BlessingLevel
{
	GENERATED_BODY()

	/* 붙은 행동의 피해 증가 (만분율, 2000 = +20%) */
	UPROPERTY(EditDefaultsOnly, Meta = (ClampMin = "0"))
	int32 ActionIncreaseRate = 0;
};

/* 행동 축복 1개 — 계열과 행동이 같은 줄은 하나뿐 */
USTRUCT(BlueprintType)
struct FJY_BlessingEntry
{
	GENERATED_BODY()

	/* 계열 — 이 축복을 낀 행동의 피해 속성이 된다 */
	UPROPERTY(EditDefaultsOnly, Meta = (Categories = "Element"))
	FGameplayTag ElementTag;

	/* 붙는 행동 (Skill.BasicAttack 등) */
	UPROPERTY(EditDefaultsOnly, Meta = (Categories = "Skill"))
	FGameplayTag ActionTag;

	/* 그 행동으로 맞힌 적에 거는 상태이상 (비우면 안 건다) — 수치는 DA_JY_StatusEffectData */
	UPROPERTY(EditDefaultsOnly, Meta = (Categories = "Status.Effect"))
	FGameplayTag StatusTag;

	/* 레벨별 수치 — [0]이 1레벨, 칸 수가 최대 레벨 */
	UPROPERTY(EditDefaultsOnly)
	TArray<FJY_BlessingLevel> Levels;
};

/* 모든 행동 축복 (DA_JY_BlessingData) */
UCLASS(BlueprintType, Const)
class UJY_BlessingData : public UDataAsset
{
	GENERATED_BODY()

public:
	/* 계열과 행동으로 축복 줄 찾기. 없으면 nullptr */
	const FJY_BlessingEntry* FindBlessing(const FGameplayTag& ElementTag, const FGameplayTag& ActionTag) const;

public:
	/* 설정값 — DA_JY_BlessingData */

	/* 행동 축복 목록 */
	UPROPERTY(EditDefaultsOnly, Category = "Blessing", Meta = (TitleProperty = "{ElementTag} / {ActionTag}"))
	TArray<FJY_BlessingEntry> Blessings;
};
