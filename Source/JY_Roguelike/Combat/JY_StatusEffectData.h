#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "JY_StatusEffectData.generated.h"

class UGameplayEffect;
class UNiagaraDataChannelAsset;
struct FJY_EnemyStatusFragment;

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

	/* 게이지형 (빙결) — 맞을 때마다 게이지가 이만큼 참 (가득 = 1). 0이면 기간형. 게이지형은 기간·틱 칸 대신 아래 칸을 쓴다 */
	UPROPERTY(EditDefaultsOnly, Category = "Mass|Gauge", Meta = (ClampMin = "0", ClampMax = "1"))
	float MassGaugePerHit = 0.0f;

	/* 안 맞는 동안 초당 줄어드는 게이지 */
	UPROPERTY(EditDefaultsOnly, Category = "Mass|Gauge", Meta = (ClampMin = "0", EditCondition = "MassGaugePerHit > 0"))
	float MassGaugeDecayPerSecond = 0.25f;

	/* 게이지가 가득 차기 직전의 느려짐 (0.6 = 60% 느림) — 게이지에 비례 */
	UPROPERTY(EditDefaultsOnly, Category = "Mass|Gauge", Meta = (ClampMin = "0", ClampMax = "1", EditCondition = "MassGaugePerHit > 0"))
	float MassMaxSlow = 0.6f;

	/* 게이지가 가득 차면 거는 상태 (빙결 → 얼음) — 걸면 게이지는 0부터 */
	UPROPERTY(EditDefaultsOnly, Category = "Mass|Gauge", Meta = (Categories = "Status.Effect", EditCondition = "MassGaugePerHit > 0"))
	FGameplayTag MassFullGaugeStatusTag;

	/* 걸린 동안 Mass 적 시간 배율 — 이동과 모션에 곱한다 (얼음 = 0) */
	UPROPERTY(EditDefaultsOnly, Category = "Mass", Meta = (ClampMin = "0", ClampMax = "1"))
	float MassTimeScale = 1.0f;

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

	/* Mass 적 시간 배율 — 걸린 상태의 MassTimeScale을 곱한다 (얼음 = 0). 클라는 복제받은 비트로 모션 속도를 정한다 */
	float ComputeMassTimeScale(uint8 StatusFlags) const;

	/* Mass 적이 멈춰 있나 — 시간 배율 0인 상태(얼음)가 걸렸으면 참 */
	bool IsMassEnemyStopped(uint8 StatusFlags) const;

	/* [Server] Mass 적 이동 속도 배율 — 시간 배율 × 게이지형 상태(빙결)의 느려짐 */
	float ComputeMassSpeedScale(const FJY_EnemyStatusFragment& Status) const;

public:
	/* 설정값 — DA_JY_StatusEffectData */

	/* 상태이상 목록 */
	UPROPERTY(EditDefaultsOnly, Category = "Status", Meta = (TitleProperty = "StatusTag"))
	TArray<FJY_StatusEffectEntry> StatusEffects;
};
