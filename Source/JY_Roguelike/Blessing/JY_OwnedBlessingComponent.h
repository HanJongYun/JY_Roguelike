#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "JY_OwnedBlessingComponent.generated.h"

class UNiagaraSystem;

struct FJY_BlessingEntry;

/* 가진 축복 목록이 바뀜 (얻기·레벨업·교체·사라짐) */
DECLARE_MULTICAST_DELEGATE(FJY_OwnedBlessingsChangedDelegate);

/* 가진 행동 축복 1개 — 수치는 DA_JY_BlessingData의 Blessings에서 계열·행동으로 찾는다 */
USTRUCT()
struct FJY_OwnedBlessing
{
	GENERATED_BODY()

	UPROPERTY()
	FGameplayTag ElementTag;

	UPROPERTY()
	FGameplayTag ActionTag;

	/* 1부터 */
	UPROPERTY()
	int32 Level = 1;
};

/* 가진 패시브 축복 1개 — 수치는 DA_JY_BlessingData의 Passives에서 계열로 찾는다 */
USTRUCT()
struct FJY_OwnedPassiveBlessing
{
	GENERATED_BODY()

	UPROPERTY()
	FGameplayTag ElementTag;

	/* 1부터 */
	UPROPERTY()
	int32 Level = 1;
};

/* 캐릭터가 가진 축복 — 타격 순간 그 행동의 속성·상태이상·피해 증가를 알려 준다. 목록은 조종 클라에도 복제 (이펙트용) */
UCLASS(ClassGroup = (JY))
class UJY_OwnedBlessingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UJY_OwnedBlessingComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:
	/* [Server] 행동 축복 얻기 — 같은 축복이면 레벨업, 같은 행동의 다른 축복이면 교체 */
	void AddBlessing(const FGameplayTag& ElementTag, const FGameplayTag& ActionTag);

	/* [Server] 패시브 축복 얻기 — 그 계열 행동 축복이 있어야 한다. 이미 가졌으면 레벨업 */
	void AddPassiveBlessing(const FGameplayTag& ElementTag);

	/* [Server] Duo 축복 얻기 — 필요한 두 계열의 행동 축복이 다 있어야 한다 */
	void AddDuoBlessing(const FGameplayTag& DuoTag);

	/* [Server] [OwnClient] 이 행동에 붙은 축복. 없으면 nullptr */
	const FJY_BlessingEntry* FindActionBlessing(const FGameplayTag& ActionTag) const;

	/* [OwnClient] 가진 행동 축복이 이 이펙트 자리를 정했으면 true (값이 비면 OutEffect = nullptr, 그 자리 끔). false면 부르는 쪽 기본 이펙트 */
	static bool FindActionEffect(const AActor* OwnerActor, const FGameplayTag& ActionTag, const FGameplayTag& EffectSlotTag, UNiagaraSystem*& OutEffect);

	/* [Server] 이 행동에 붙은 축복의 피해 증가 (만분율) */
	int32 GetActionIncreaseRate(const FGameplayTag& ActionTag) const;

	/* 가진 축복 목록 읽기 — 3택1 카드를 뽑을 때 레벨·교체·Duo 조건을 본다 */
	const TArray<FJY_OwnedBlessing>& GetOwnedBlessings() const { return OwnedBlessings; }
	const TArray<FJY_OwnedPassiveBlessing>& GetOwnedPassiveBlessings() const { return OwnedPassiveBlessings; }
	const FGameplayTagContainer& GetOwnedDuoTags() const { return OwnedDuoTags; }

	/* [Server] 이 계열 패시브의 피해 증가 (만분율) — 타격과 상태이상 틱에 같이 쓴다 */
	int32 GetElementIncreaseRate(const FGameplayTag& ElementTag) const;

	/* [Server] 이 계열 공격이 이 상태이상들에 걸린 적을 때릴 때, 가진 Duo의 피해 증가 합 (만분율) */
	int32 GetDuoIncreaseRate(const FGameplayTag& AttackElementTag, const FGameplayTagContainer& TargetStatusTags) const;

private:
	/* [OwnClient] 복제로 목록이 바뀜 — 세 목록이 같은 함수를 쓴다 */
	UFUNCTION()
	void OnRep_OwnedBlessings();

	/* [Server] [OwnClient] 바뀜 알리기 */
	void BroadcastOwnedBlessingsChanged();

	/* 이 행동에 붙은 축복의 목록 번호. 없으면 INDEX_NONE */
	int32 FindOwnedBlessingIndex(const FGameplayTag& ActionTag) const;

	/* 이 계열의 행동 축복을 하나라도 가졌는지 */
	bool HasElementBlessing(const FGameplayTag& ElementTag) const;

	/* 이 계열의 행동 축복이 하나도 없으면 그 계열에 딸린 패시브·Duo를 지운다 */
	void RemoveBlessingsWithoutElement(const FGameplayTag& ElementTag);

public:
	/* 델리게이트 */

	/* [Server] [OwnClient] 가진 축복이 바뀜 — 축복 UI·이펙트가 다시 읽는다 */
	FJY_OwnedBlessingsChangedDelegate OnOwnedBlessingsChanged;

private:
	/* 가진 축복 — 조종 클라에만 복제 (ReplicatedUsing = OnRep_OwnedBlessings) */

	/* 행동 축복 — 행동 하나에 하나 */
	UPROPERTY(ReplicatedUsing = OnRep_OwnedBlessings)
	TArray<FJY_OwnedBlessing> OwnedBlessings;

	/* 패시브 축복 — 계열 하나에 하나 */
	UPROPERTY(ReplicatedUsing = OnRep_OwnedBlessings)
	TArray<FJY_OwnedPassiveBlessing> OwnedPassiveBlessings;

	/* Duo 축복 — 수치는 DA_JY_BlessingData의 Duos에서 태그로 찾는다 */
	UPROPERTY(ReplicatedUsing = OnRep_OwnedBlessings)
	FGameplayTagContainer OwnedDuoTags;
};
