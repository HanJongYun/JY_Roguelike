#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "JY_BlessingData.generated.h"

class UNiagaraSystem;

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

	/* 휘두르기 이펙트 — 몽타주 노티파이의 이펙트 자리 태그 → 이펙트. 없는 자리는 노티파이의 기본 이펙트 */
	UPROPERTY(EditDefaultsOnly, Category = "Effect", Meta = (Categories = "Vfx.Slot"))
	TMap<FGameplayTag, TObjectPtr<UNiagaraSystem>> SwingEffects;

	/* 맞은 적 자리에 띄우는 이펙트 (비우면 기본 맞힘 연출만) */
	UPROPERTY(EditDefaultsOnly, Category = "Effect")
	TObjectPtr<UNiagaraSystem> HitEffect;

	/* 맞힐 때 공격자에게 보내는 이벤트 (번개 튕김 GA 발동 등, 비우면 안 보냄) */
	UPROPERTY(EditDefaultsOnly, Category = "Effect", Meta = (Categories = "Event"))
	FGameplayTag HitEventTag;
};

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

/* 모든 축복 (DA_JY_BlessingData) — 행동·패시브·Duo를 종류별 목록으로 한 에셋에 모은다 */
UCLASS(BlueprintType, Const)
class UJY_BlessingData : public UDataAsset
{
	GENERATED_BODY()

public:
	/* 계열과 행동으로 행동 축복 줄 찾기. 없으면 nullptr */
	const FJY_BlessingEntry* FindBlessing(const FGameplayTag& ElementTag, const FGameplayTag& ActionTag) const;

	/* 계열로 패시브 줄 찾기. 없으면 nullptr */
	const FJY_PassiveBlessingEntry* FindPassive(const FGameplayTag& ElementTag) const;

	/* 태그로 Duo 줄 찾기. 없으면 nullptr */
	const FJY_DuoBlessingEntry* FindDuo(const FGameplayTag& DuoTag) const;

public:
	/* 설정값 — DA_JY_BlessingData */

	/* 행동 축복 목록 */
	UPROPERTY(EditDefaultsOnly, Category = "Blessing", Meta = (TitleProperty = "{ElementTag} / {ActionTag}"))
	TArray<FJY_BlessingEntry> Blessings;

	/* 패시브 축복 목록 */
	UPROPERTY(EditDefaultsOnly, Category = "Blessing", Meta = (TitleProperty = "ElementTag"))
	TArray<FJY_PassiveBlessingEntry> Passives;

	/* Duo 축복 목록 */
	UPROPERTY(EditDefaultsOnly, Category = "Blessing", Meta = (TitleProperty = "DuoTag"))
	TArray<FJY_DuoBlessingEntry> Duos;
};
