#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "JY_BlessingData.generated.h"

class UNiagaraSystem;
class AJY_Object;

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

	/* 카드·HUD에 보이는 이름 (예: 불꽃 공격) */
	UPROPERTY(EditDefaultsOnly, Category = "Display")
	FText DisplayName;

	/* 카드 설명 — 무엇을 하는지 한 문장 + 수치 줄. {0} = 피해 증가 (예: "기본 공격이 불 속성이 됩니다.\
기본 공격 피해 {0}") */
	UPROPERTY(EditDefaultsOnly, Category = "Display", Meta = (MultiLine = "true"))
	FText Description;

	/* 카드·HUD 아이콘 */
	UPROPERTY(EditDefaultsOnly, Category = "Display")
	TSoftObjectPtr<class UTexture2D> Icon;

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

	/* 스킬이 물체를 놓을 때 더 놓을 물체 (화살비 마지막 폭발·화염지대 등) — 스킬 줄 HitSpawnActors와 함께 놓인다 */
	UPROPERTY(EditDefaultsOnly, Category = "Spawn")
	TArray<TSubclassOf<AJY_Object>> HitSpawnActors;

	/* 맞은 적마다 그 자리 바닥에 놓을 물체 (발도 폭발 등, 비우면 안 놓음) */
	UPROPERTY(EditDefaultsOnly, Category = "Spawn")
	TArray<TSubclassOf<AJY_Object>> TargetSpawnActors;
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

	/* 카드·HUD에 보이는 이름 (예: 불의 힘) */
	UPROPERTY(EditDefaultsOnly, Category = "Display")
	FText DisplayName;

	/* 카드 설명 — 무엇을 하는지 한 문장 + 수치 줄. {0} = 피해 증가 (예: "불 속성 피해와 화상 피해가 늘어납니다.\
불 속성·화상 피해 {0}") */
	UPROPERTY(EditDefaultsOnly, Category = "Display", Meta = (MultiLine = "true"))
	FText Description;

	/* 카드·HUD 아이콘 */
	UPROPERTY(EditDefaultsOnly, Category = "Display")
	TSoftObjectPtr<class UTexture2D> Icon;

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

	/* 카드·HUD에 보이는 이름 (예: 불과 서리) */
	UPROPERTY(EditDefaultsOnly, Category = "Display")
	FText DisplayName;

	/* 카드 설명 — 무엇을 하는지 한 문장 + 수치 줄. {0} = 피해 증가 (예: "화상에 걸린 적에게 주는 서리 속성 피해가 늘어납니다.\
서리 속성 피해 {0}") */
	UPROPERTY(EditDefaultsOnly, Category = "Display", Meta = (MultiLine = "true"))
	FText Description;

	/* 카드·HUD 아이콘 */
	UPROPERTY(EditDefaultsOnly, Category = "Display")
	TSoftObjectPtr<class UTexture2D> Icon;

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

	/* 계열 색 (스킬 칸 테두리 등 UI 표시용). 없는 계열이면 흰색 */
	FLinearColor GetElementColor(const FGameplayTag& ElementTag) const;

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

	/* 계열 (Element.*) → UI에서 그 계열을 나타내는 색 */
	UPROPERTY(EditDefaultsOnly, Category = "Element", Meta = (Categories = "Element"))
	TMap<FGameplayTag, FLinearColor> ElementColors;

	/* 3택1 카드 글자 틀 — 수치·이름은 코드가 채운다 */

	/* 피해 증가 표시 — {0} 퍼센트 (예: +{0}%) */
	UPROPERTY(EditDefaultsOnly, Category = "Card")
	FText RateFormat;

	/* 레벨업 카드의 피해 증가 표시 — {0} 지금, {1} 올린 뒤 (예: +{0}% → +{1}%) */
	UPROPERTY(EditDefaultsOnly, Category = "Card")
	FText RateLevelUpFormat;

	/* 레벨 표시 — {0} 레벨 (예: Lv {0}) */
	UPROPERTY(EditDefaultsOnly, Category = "Card")
	FText LevelFormat;

	/* 레벨업 카드의 레벨 표시 — {0} 지금, {1} 올린 뒤 (예: Lv {0} → {1}) */
	UPROPERTY(EditDefaultsOnly, Category = "Card")
	FText LevelUpFormat;

	/* 상황 칸: 처음 얻는 카드 (예: [새 축복]) */
	UPROPERTY(EditDefaultsOnly, Category = "Card")
	FText NewStateText;

	/* 상황 칸: 이미 가진 축복의 레벨업 카드 (예: [레벨 업]) */
	UPROPERTY(EditDefaultsOnly, Category = "Card")
	FText LevelUpStateText;

	/* 상황 칸: Duo 카드 (예: [Duo]) */
	UPROPERTY(EditDefaultsOnly, Category = "Card")
	FText DuoStateText;

	/* 상황 칸: 교체 카드 — {0} 사라지는 축복 이름, {1} 그 레벨 (예: [교체] 사라지는 축복: {0} Lv {1}) */
	UPROPERTY(EditDefaultsOnly, Category = "Card")
	FText ReplaceStateFormat;

	/* 상황 칸: 교체로 딸려 사라지는 축복 — {0} 이름들 (예: 함께 사라짐: {0}) */
	UPROPERTY(EditDefaultsOnly, Category = "Card")
	FText AlsoRemovedFormat;
};
