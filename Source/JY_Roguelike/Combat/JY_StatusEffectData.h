#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "JY_StatusEffectData.generated.h"

class UGameplayEffect;
class UNiagaraDataChannelAsset;

/* 몸 이펙트 위치를 적 몸 어디에 찍을지 */
UENUM()
enum class EJY_MassBodyEffectPoints : uint8
{
	/* 앞·몸통·뒤 세 점 */
	BodyPoints,

	/* 몸통 한 점 */
	BodyCenter,
};

/* Mass 적 몸 이펙트 하나 — 적 위치를 받을 데이터 채널과 찍을 위치 */
USTRUCT(BlueprintType)
struct FJY_MassBodyEffect
{
	GENERATED_BODY()

	/* 걸린 적 위치를 받는 데이터 채널 (NDC_JY_MassStatus_*) */
	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UNiagaraDataChannelAsset> Channel;

	UPROPERTY(EditDefaultsOnly)
	EJY_MassBodyEffectPoints Points = EJY_MassBodyEffectPoints::BodyPoints;
};

/* 상태이상 1종 수치 */
USTRUCT(BlueprintType)
struct FJY_StatusEffectEntry
{
	GENERATED_BODY()

	/* 상태이상 식별 (Status.Effect.Burning 등) — 거는 GE가 붙이는 태그와 같다 */
	UPROPERTY(EditDefaultsOnly, Meta = (Categories = "Status.Effect"))
	FGameplayTag StatusTag;

	/* 축복 카드에 붙는 수치 줄 — {0} 기간(초), {1} 틱 간격(초), {2} 한 틱 피해. Mass 적 기준 (예: 화상 {0}초 ({1}초마다 피해 {2})) */
	UPROPERTY(EditDefaultsOnly, Category = "Display")
	FText CardFormat;

	/* ASC 대상에 거는 기간형 GE (GE_JY_Burn 등) */
	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UGameplayEffect> EffectClass;

	/* 한 틱 피해 — EffectClass의 SetByCaller.Damage */
	UPROPERTY(EditDefaultsOnly, Meta = (ClampMin = "0"))
	float TickDamage = 0.0f;

	/* Mass 적에게 걸리는 기간 (초) — 0이면 Mass 적에게는 안 걸린다 */
	UPROPERTY(EditDefaultsOnly, Category = "Mass", Meta = (ClampMin = "0"))
	float MassDurationSeconds = 0.0f;

	/* Mass 적의 틱 간격 (초) */
	UPROPERTY(EditDefaultsOnly, Category = "Mass", Meta = (ClampMin = "0"))
	float MassTickIntervalSeconds = 0.0f;

	/* Mass 적의 한 틱 피해 */
	UPROPERTY(EditDefaultsOnly, Category = "Mass", Meta = (ClampMin = "0"))
	float MassTickDamage = 0.0f;

	/* Mass 적 몸 이펙트 목록 — 클라가 걸린 적 위치를 줄마다 그 채널에 쓴다 */
	UPROPERTY(EditDefaultsOnly, Category = "Mass", Meta = (TitleProperty = "Channel"))
	TArray<FJY_MassBodyEffect> MassBodyEffects;

	/* Mass 적 몸 색 — RGB = 섞을 색, A = 세기(0이면 색 안 바뀜) */
	UPROPERTY(EditDefaultsOnly, Category = "Mass")
	FLinearColor MassBodyColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.0f);
};

/* 모든 상태이상 수치 (DA_JY_StatusEffectData) */
UCLASS(BlueprintType, Const)
class UJY_StatusEffectData : public UDataAsset
{
	GENERATED_BODY()

public:
	/* 태그로 상태이상 칸 찾기. 없으면 nullptr */
	const FJY_StatusEffectEntry* FindStatusEffect(const FGameplayTag& StatusTag) const;

	/* 태그로 상태이상 번호(목록 순서) 찾기. 없으면 INDEX_NONE — Mass 적은 이 번호로 상태를 구분한다 */
	int32 FindStatusEffectIndex(const FGameplayTag& StatusTag) const;

	/* Mass 적의 상태 비트를 상태이상 태그로 바꿔 더한다 — Actor 적과 같은 태그로 조건을 보게 */
	void AppendStatusTags(uint8 StatusFlags, FGameplayTagContainer& OutStatusTags) const;

public:
	/* 설정값 — DA_JY_StatusEffectData */

	/* 상태이상 목록 */
	UPROPERTY(EditDefaultsOnly, Category = "Status", Meta = (TitleProperty = "StatusTag"))
	TArray<FJY_StatusEffectEntry> StatusEffects;
};
