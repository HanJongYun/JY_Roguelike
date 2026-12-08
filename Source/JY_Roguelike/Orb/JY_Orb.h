#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "JY_Orb.generated.h"

class UNiagaraComponent;
class USphereComponent;
class UJY_EnemyDefinition;

/* 적이 떨어뜨린 구슬 1개 — 서버가 만들고 클라에 복제된다. 플레이어가 가까이 오면 끌려와 흡수된다 */
UCLASS()
class AJY_Orb : public AActor
{
	GENERATED_BODY()

public:
	AJY_Orb();

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

public:
	/* 몹 정의의 확률로 굴려 당첨이면 그 자리에 구슬을 만든다 (서버) */
	static void SpawnDrop(UWorld& World, const UJY_EnemyDefinition& EnemyDefinition, const FVector& Location);

	/* 이 레벨의 구슬을 그 자리에 만든다 (서버) */
	static void SpawnOrb(UWorld& World, int32 OrbLevel, const FVector& Location);

	/* 남은 구슬을 전부 플레이어에게 끌어온다 (서버, 방 클리어) */
	static void AttractAll(UWorld& World);

private:
	/* 플레이어에게 날아가기 시작한다 — 날아가는 시간이 끝나면 흡수 */
	void StartAttract(const APawn& PlayerPawn);

	/* 날아가는 시간이 끝남 — 플레이어 쿨타임을 줄이고 잠시 뒤 지운다 */
	void Absorb();

	UFUNCTION()
	void OnRep_FlightSeconds();

	/* 도착 — 플레이어 몸에 흡수 이펙트를 붙여 내고 숨긴다 */
	void FinishFlight(const APawn* PlayerPawn);

private:
	UPROPERTY(VisibleAnywhere, Category = "JY|Orb")
	TObjectPtr<USphereComponent> SphereComponent;

	/* 이펙트 에셋은 레벨 표(DA_JY_Orb)에서 BeginPlay 때 넣는다 */
	UPROPERTY(VisibleAnywhere, Category = "JY|Orb")
	TObjectPtr<UNiagaraComponent> NiagaraComponent;

private:
	/* 복제 */

	/* ReplicatedUsing 없음, 만들 때 한 번 정해져 클라는 BeginPlay에서 읽는다 — UJY_OrbData::Levels 배열 번호 */
	UPROPERTY(Replicated)
	uint8 Level = 0;

	/* ReplicatedUsing 없음, 끌림을 시작한 서버 시각 — OnRep_FlightSeconds에서 같이 읽는다 */
	UPROPERTY(Replicated)
	double AttractServerTime = 0.0;

	/* 플레이어까지 날아가는 시간 (초), 0이면 바닥에 있음 */
	UPROPERTY(ReplicatedUsing = OnRep_FlightSeconds)
	float FlightSeconds = 0.0f;

private:
	/* 클라 — 날아가기 시작한 자리 */

	FVector FlightStartLocation = FVector::ZeroVector;

	/* 서버 */

	FTimerHandle AbsorbTimerHandle;

	/* 끌어당긴 플레이어 — 흡수할 때 이 플레이어의 쿨타임을 줄인다 */
	TWeakObjectPtr<const APawn> AttractPawn;
};
