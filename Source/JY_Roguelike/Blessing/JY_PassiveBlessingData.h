#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "JY_PassiveBlessingData.generated.h"

/* 패시브 축복 한 레벨의 수치 */
USTRUCT(BlueprintType)
struct FJY_PassiveBlessingLevel
{
	GENERATED_BODY()

	/* 그 계열 피해 전부의 증가 — 타격과 상태이상 틱 (만분율, 1500 = +15%) */
	UPROPERTY(EditDefaultsOnly, Meta = (ClampMin = "0"))
	int32 ElementIncreaseRate = 0;
};

/* 패시브 축복 1개 — 계열마다 한 줄 */
USTRUCT(BlueprintType)
struct FJY_PassiveBlessingEntry
{
	GENERATED_BODY()

	/* 피해가 늘어나는 계열 */
	UPROPERTY(EditDefaultsOnly, Meta = (Categories = "Element"))
	FGameplayTag ElementTag;

	/* 레벨별 수치 — [0]이 1레벨, 칸 수가 최대 레벨 */
	UPROPERTY(EditDefaultsOnly)
	TArray<FJY_PassiveBlessingLevel> Levels;
};

/* 모든 패시브 축복 (DA_JY_PassiveBlessingData) */
UCLASS(BlueprintType, Const)
class UJY_PassiveBlessingData : public UDataAsset
{
	GENERATED_BODY()

public:
	/* 계열로 패시브 줄 찾기. 없으면 nullptr */
	const FJY_PassiveBlessingEntry* FindPassive(const FGameplayTag& ElementTag) const;

public:
	/* 설정값 — DA_JY_PassiveBlessingData */

	/* 패시브 축복 목록 */
	UPROPERTY(EditDefaultsOnly, Category = "Blessing", Meta = (TitleProperty = "ElementTag"))
	TArray<FJY_PassiveBlessingEntry> Passives;
};
