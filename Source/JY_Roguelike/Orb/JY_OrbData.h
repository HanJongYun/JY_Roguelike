#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "JY_OrbData.generated.h"

class AJY_Orb;
class UNiagaraSystem;

/* 구슬 레벨 하나 — 모습과 먹었을 때 주는 것 */
USTRUCT()
struct FJY_OrbLevel
{
	GENERATED_BODY()

	/* 바닥에 놓인 구슬 이펙트 — 색은 Color를 User.Color로 넣는다 */
	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<UNiagaraSystem> NiagaraSystem;

	/* 이펙트 크기 배율 */
	UPROPERTY(EditDefaultsOnly, Meta = (ClampMin = "0.0"))
	float Scale = 1.0f;

	/* 구슬 색 — 바닥 구슬과 먹었을 때 몸에서 터지는 이펙트에 같이 쓴다 (두 이펙트의 User.Color) */
	UPROPERTY(EditDefaultsOnly)
	FLinearColor Color = FLinearColor::White;

	/* 스킬마다 전체 쿨타임의 이 비율만큼 줄인다 (만분율, 10000 = 쿨타임 초기화) */
	UPROPERTY(EditDefaultsOnly, Meta = (ClampMin = "0", ClampMax = "10000"))
	int32 CooldownReductionRate = 1000;

	UPROPERTY(EditDefaultsOnly, Meta = (ClampMin = "0"))
	int32 Gold = 1;
};

/* 적이 떨어뜨리는 구슬 (에셋 DA_JY_Orb) — 몹 정의는 레벨 번호만 고른다 */
UCLASS(Const)
class UJY_OrbData : public UDataAsset
{
	GENERATED_BODY()

public:
	/* 설정값 — DA_JY_Orb 에셋에서 지정 */

	/* 만들 구슬 Actor (BP_JY_Orb) */
	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<AJY_Orb> OrbClass;

	/* 배열 번호 = 구슬 레벨 (UJY_EnemyDefinition::OrbLevel). 0 = 일반, 1 = 엘리트 */
	UPROPERTY(EditDefaultsOnly)
	TArray<FJY_OrbLevel> Levels;

	/* 플레이어가 이 거리 안에 들어오면 끌려온다 (cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Attract", Meta = (ClampMin = "0.0"))
	float AttractRadius = 200.0f;

	/* 날아오는 빠르기 (cm/s) — 날아오는 시간 = 거리 ÷ 빠르기 */
	UPROPERTY(EditDefaultsOnly, Category = "Attract", Meta = (ClampMin = "1.0"))
	float AttractSpeed = 1500.0f;

	/* 날아오는 시간의 하한 (초) — 바로 옆에 떨어져도 날아오는 모습이 보이게 */
	UPROPERTY(EditDefaultsOnly, Category = "Attract", Meta = (ClampMin = "0.0"))
	float MinFlightSeconds = 0.1f;

	/* 날아오는 시간의 상한 (초) — 방 클리어 때 멀리 있는 구슬도 금방 오게 */
	UPROPERTY(EditDefaultsOnly, Category = "Attract", Meta = (ClampMin = "0.0"))
	float MaxFlightSeconds = 0.6f;

	/* 플레이어 몸에 붙어 한 번 터지는 이펙트 — 색은 레벨마다 User.Color로 넣는다 */
	UPROPERTY(EditDefaultsOnly, Category = "Attract")
	TObjectPtr<UNiagaraSystem> AbsorbNiagaraSystem;

	/* 흡수한 뒤 서버가 구슬을 지우기까지 (초) — 끌림 알림이 늦게 간 클라도 끝까지 날아오게 */
	UPROPERTY(EditDefaultsOnly, Category = "Attract", Meta = (ClampMin = "0.0"))
	float AbsorbedDestroyDelaySeconds = 0.5f;
};
