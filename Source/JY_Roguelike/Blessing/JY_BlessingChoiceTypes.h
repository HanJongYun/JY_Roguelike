#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "JY_BlessingChoiceTypes.generated.h"

/* 3택1 카드가 주는 축복의 종류 — DA_JY_BlessingData의 어느 목록 줄인지 */
UENUM()
enum class EJY_BlessingKind : uint8
{
	/* 행동 축복 (Blessings) — 계열 + 행동 */
	Action,

	/* 패시브 축복 (Passives) — 계열 */
	Passive,

	/* Duo 축복 (Duos) — Duo 태그 */
	Duo
};

/* 3택1 카드 1장 — 서버가 만들어 조종 클라에 보낸다. 이름·설명 문장은 클라가 DA_JY_BlessingData에서 찾는다 */
USTRUCT()
struct FJY_BlessingChoiceOption
{
	GENERATED_BODY()

	UPROPERTY()
	EJY_BlessingKind Kind = EJY_BlessingKind::Action;

	/* 계열 (행동·패시브) */
	UPROPERTY()
	FGameplayTag ElementTag;

	/* 붙는 행동 (행동 축복만) */
	UPROPERTY()
	FGameplayTag ActionTag;

	/* Duo 줄 이름 (Duo만) */
	UPROPERTY()
	FGameplayTag DuoTag;

	/* 지금 가진 레벨 — 0이면 새로 얻는 카드, 1 이상이면 레벨업 카드 */
	UPROPERTY()
	int32 CurrentLevel = 0;

	/* 교체 카드 — 이 행동에 지금 붙어 있는 다른 계열 (교체가 아니면 빈 태그) */
	UPROPERTY()
	FGameplayTag ReplacedElementTag;

	/* 교체로 사라지는 행동 축복의 레벨 */
	UPROPERTY()
	int32 ReplacedLevel = 0;

	/* 교체로 그 계열 행동 축복이 0개가 되어 그 계열 패시브도 사라지는지 */
	UPROPERTY()
	bool bRemovesPassive = false;

	/* 교체로 함께 사라지는 Duo들 */
	UPROPERTY()
	FGameplayTagContainer RemovedDuoTags;

	/* 이 축복이 거는 상태이상의 한 틱 실제 피해 — 가진 계열 패시브를 곱한 값 (상태이상이 없으면 0) */
	UPROPERTY()
	float StatusTickDamage = 0.0f;
};
