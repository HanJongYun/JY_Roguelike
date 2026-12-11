#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Mass/EntityHandle.h"
#include "Mass/ExternalSubsystemTraits.h"
#include "Mass/JY_MassTypes.h"
#include "Mass/Navigation/JY_NavFlowField.h"
#include "JY_MassEnemySubsystem.generated.h"

class ARecastNavMesh;
class UMassEntityConfigAsset;
class UJY_EnemyDefinition;
class AJY_RoomEnemyNetActor;
struct FJY_EnemyState;
struct FAnimSequenceTrackAutoPlayData;
struct FMassEntityManager;
struct FJY_FastArrayEnemyContainer;
struct FJY_HitShape;
struct FJY_CombatTarget;
struct FMassExecutionContext;

DECLARE_MULTICAST_DELEGATE(FJY_OnAliveEnemyCountReached);

/* 적 공격 1번의 판정 — 공격 태스크가 넣고 서브시스템이 게임 스레드에서 플레이어에게 준다 */
struct FJY_PendingEnemyAttack
{
	/* 공격한 적의 위치·방향 */
	FTransform Origin;

	FJY_HitShape HitShape;

	float Damage = 0.0f;
};

/* 죽기 시작한 적 1마리 — Dying 태스크가 넣고 서브시스템이 게임 스레드에서 구슬을 굴린다 */
struct FJY_PendingEnemyDeath
{
	/* 죽은 자리 바닥 */
	FVector Location;

	/* UJY_GameData::EnemyDefinitions 배열 번호 */
	uint8 DefinitionIndex = 0;
};

/* 적 종류 하나의 공격 차례 */
struct FJY_AttackTokenPool
{
	int32 MaxAttackers = 0;

	/* 차례를 받은 적 — 공격 태스크를 나갈 때 돌려준다 */
	TSet<FMassEntityHandle> Attackers;

	/* 기다리는 적, 앞이 먼저 — 거리 밖으로 나가면 중간에서 빠져 TDeque가 아닌 TArray */
	TArray<FMassEntityHandle> WaitingEntities;
};

/* Mass 적을 만들고 지우는 곳 — 서버는 웨이브·치트로, 클라는 복제 데이터를 받아 자기 엔티티를 만든다 */
UCLASS()
class UJY_MassEnemySubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

public:
	/* 적 종류의 설계도로 위치마다 1마리씩 만들고 복제 데이터를 붙인다 — SpawnWarningSeconds 동안 예고(Spawning) 뒤 움직인다 */
	TArray<FMassEntityHandle> SpawnWave(const UJY_EnemyDefinition& EnemyDefinition, TConstArrayView<FVector> Locations, float SpawnWarningSeconds);

	/* 서버 적을 전부 지운다 — 클라 적도 복제로 따라 지워진다 */
	void DestroyAllEnemies();

	/* 살아 있는(죽는 중이 아닌) 서버 적 수 */
	int32 GetAliveEnemyCount() const { return AliveEnemyCount; }

	/* 살아 있는 적이 이 수 이하가 되면 OnAliveEnemyCountReached를 한 번 보낸다 — 새로 걸면 이전 기준은 버린다 */
	void WatchAliveEnemyCount(int32 Threshold);

	/* 적 1마리가 죽기 시작함 (Dying 태스크가 부른다) — 살아 있는 수를 줄이고, 기준 도달 알림·구슬 굴리기는 다음 PrePhysics 시작에 한다 */
	void NotifyEnemyDying(const FVector& Location, uint8 DefinitionIndex);

	/* 서버 적 전부를 한 방향으로 옮긴다 (치트 시험용) */
	void MoveAllEnemies(const FVector& Offset);

	/* 서버 적 전부에게 피해를 준다 (치트 시험용) */
	void DamageAllEnemies(float Damage);

	/* 중심에서 반경 안의 적을 바깥쪽으로 날린다 (서버) — 힘 ÷ 적의 질량 = 속도. HorizontalImpulse = 바깥으로 미는 힘, VerticalImpulse = 위로 띄우는 힘 */
	void KnockbackEnemies(const FVector& Center, float Radius, float HorizontalImpulse, float VerticalImpulse);

	/* 새로 받은 복제 데이터마다 그 종류의 설계도로 엔티티를 만든다 */
	void SpawnReplicatedEnemies(const FJY_FastArrayEnemyContainer& EnemyContainer, TConstArrayView<int32> AddedIndices);

	/* 값이 바뀐 복제 데이터를 클라 엔티티에 반영한다 */
	void UpdateReplicatedEnemies(const FJY_FastArrayEnemyContainer& EnemyContainer, TConstArrayView<int32> ChangedIndices);

	/* 지워질 복제 데이터의 클라 엔티티를 지운다 */
	void DestroyReplicatedEnemies(const FJY_FastArrayEnemyContainer& EnemyContainer, TConstArrayView<int32> RemovedIndices);

	AJY_RoomEnemyNetActor* GetRoomEnemyNetActor() const { return RoomEnemyNetActor; }

	/* 플레이어 쪽으로 가는 다각형별 다음 걸음 (서버) */
	const FJY_NavFlowField& GetFlowField() const { return FlowField; }

	/* 이번 프레임 시작 때 복사한 플레이어 위치 = 캡슐 중심 (서버) — 사거리·타격처럼 몸 기준일 때 */
	const FVector& GetPlayerLocation() const { return PlayerLocation; }

	/* 플레이어 캡슐 반지름 (서버) */
	float GetPlayerRadius() const { return PlayerRadius; }

	/* 플레이어 캡슐 반높이 (서버) */
	float GetPlayerHalfHeight() const { return PlayerHalfHeight; }

	/* 이번 프레임 시작 때 복사한 월드 중력 (서버, cm/s², 아래가 음수) */
	float GetGravityZ() const { return GravityZ; }

	/* 플레이어 발밑 NavMesh 점 (서버) — 이동의 갈 곳처럼 바닥 기준일 때 */
	const FVector& GetPlayerNavLocation() const { return PlayerNavLocation; }

	/* 이 월드의 NavMesh (없으면 nullptr) */
	const ARecastNavMesh* GetNavMesh() const;

	/* 이 상태의 적이 공격에 맞나 */
	static bool CanBeHit(EJY_EnemyState State);

	/* 모양 안의 맞을 수 있는 적(CanBeHit)을 대상 목록에 더한다. Center = 모양 중심, Forward = 수평 앞 방향 */
	void FindEnemiesInShape(const FJY_HitShape& Shape, const FVector& Center, const FVector& Forward, TArray<FJY_CombatTarget>& OutTargets) const;

	/* 적 1마리의 지금 상태 — 서버는 정한 값, 클라는 복제받은 값 */
	EJY_EnemyState GetEnemyState(FMassEntityHandle Entity) const;

	/* 적 1마리가 맞고 공중에 떠 있나 — 서버는 계산한 값, 클라는 복제받은 값 */
	bool IsEnemyAirborne(FMassEntityHandle Entity) const;

	/* [Server] 적 1마리에 지금 걸린 상태이상의 비트 (번호 = 상태이상 번호) */
	uint8 GetEnemyStatusFlags(FMassEntityHandle Entity) const;

	/* 적 1마리가 받을 최종 피해·걸 상태이상(번호, 없으면 INDEX_NONE)과 그 수치·게이지 상한·날리는 힘을 쌓는다 — 다음 Mass 처리 때 피해 Processor가 반영 */
	void AddPendingHit(FMassEntityHandle Entity, float Damage, int32 StatusIndex, float StatusMagnitude, float StatusGaugeLimit, const FVector& KnockbackForce);

	/* 쌓인 것을 통째로 넘기고 비운다 */
	TMap<FMassEntityHandle, FJY_PendingMassHit> ConsumePendingHits();

	/* 죽는 모션이 끝난 적 1마리를 지운다 — 엔티티는 이번 Mass 단계 끝에, 복제 데이터는 바로 */
	void DestroyEnemy(FMassExecutionContext& Context, FMassEntityHandle Entity, int32 ReplicationID);

	/* 공격 차례 줄 맨 뒤에 선다 (Wait 태스크) — 같은 공격 수치를 쓰는 적끼리 한 줄 */
	void EnterAttackQueue(FMassEntityHandle Entity, const FJY_EnemyAttackParams& AttackParams);

	/* 줄에서 빠지고 받은 차례가 있으면 돌려준다 (Wait 태스크를 나갈 때) */
	void LeaveAttackQueue(FMassEntityHandle Entity, const FJY_EnemyAttackParams& AttackParams);

	bool HasAttackToken(FMassEntityHandle Entity, const FJY_EnemyAttackParams& AttackParams) const;

	/* 공격을 시작하며 차례를 쥔다 (Attack 태스크에 들어올 때) */
	void TakeAttackToken(FMassEntityHandle Entity, const FJY_EnemyAttackParams& AttackParams);

	/* 차례를 돌려준다 (Attack 태스크를 나갈 때) */
	void ReleaseAttackToken(FMassEntityHandle Entity, const FJY_EnemyAttackParams& AttackParams);

	/* 적 공격의 판정을 쌓는다 — 다음 PrePhysics 시작에 플레이어에게 준다 */
	void AddPendingEnemyAttack(const FJY_PendingEnemyAttack& PendingAttack);

private:
	/* Mass PrePhysics 처리 직전 — 플레이어 위치를 복사하고, 적이 있을 때만 바닥 점과 플로우 필드를 갱신한다 */
	void HandlePrePhysicsStarted(float DeltaSeconds);

	/* 새로 만든 적마다 선 자리의 다각형을 넣는다 */
	void InitializeNavPolys(TConstArrayView<FMassEntityHandle> Entities);

	/* 쌓인 적 공격마다 모양 안에 플레이어가 있으면 피해를 준다 */
	void ApplyPendingEnemyAttacks();

	/* 쌓인 죽음마다 그 종류의 확률로 구슬을 떨어뜨린다 */
	void SpawnPendingOrbDrops();

	/* 종류마다 빈 차례를 줄 앞의 적부터 주고 깨운다 */
	void GrantAttackTokens();

	/* 차례를 기다리는 적도 받은 적도 없는 줄은 지운다 — 키가 공격 수치 주소라 남겨 두지 않는다 */
	void RemoveAttackTokenPoolIfEmpty(const FJY_EnemyAttackParams& AttackParams);

	/* 공격하는 적 종류의 기획 실수(Attack 모션·AttackHit 노티파이 없음, 판정이 멈추는 거리에 안 닿음)를 드러낸다 */
	void EnsureAttackSetup(const UJY_EnemyDefinition& EnemyDefinition, FMassEntityHandle Entity, float AttackSeconds, float AttackHitSeconds) const;

private:
	/* 이 월드의 엔티티와 Fragment를 가진 엔진 저장소 */
	FMassEntityManager& GetEntityManager() const;

	TArray<FMassEntityHandle> SpawnEntitiesAt(const UMassEntityConfigAsset& EnemyConfig, TConstArrayView<FVector> Locations);

	/* 복제 데이터의 표시 값을 클라 엔티티에 넣고, 위치·방향은 보간 구간으로 적는다 — 구간 길이는 MaxInterpSeconds를 넘지 않고, bSnapToTarget이면 받은 자리에 바로 놓는다 */
	void ApplyEnemyState(FMassEntityHandle Entity, const FJY_EnemyState& EnemyState, const FVector& RoomOrigin, float ServerSeconds, float MaxInterpSeconds, bool bSnapToTarget);

	/* [OwnClient] 이 상태 비트의 적 모션 재생 속도 (얼음 = 0) */
	float ComputeEnemyAnimPlayRate(uint8 StatusFlags) const;

	/* [OwnClient] 클라 적 1마리의 모션 재생 속도 — 재생 위치는 그대로 */
	void SetEnemyAnimPlayRate(FMassEntityHandle Entity, float PlayRate);

	/* 클라 적 1마리가 지금 틀고 있는 칸의 모션을 AnimData대로 처음부터 다시 튼다 */
	void RestartEnemyAnimation(FMassEntityHandle Entity, const FAnimSequenceTrackAutoPlayData& AnimData);

public:
	/* 살아 있는 적이 WatchAliveEnemyCount 기준에 닿음 (서버, 게임 스레드 — Mass PrePhysics 시작) */
	FJY_OnAliveEnemyCountReached OnAliveEnemyCountReached;

private:
	/* 서버 */

	UPROPERTY()
	TObjectPtr<AJY_RoomEnemyNetActor> RoomEnemyNetActor;

	int32 AliveEnemyCount = 0;

	/* 알릴 기준 — INDEX_NONE이면 안 지켜봄 */
	int32 AliveEnemyCountThreshold = INDEX_NONE;

	/* 기준에 닿아 다음 PrePhysics 시작에 알릴 차례 */
	bool bAliveEnemyCountReached = false;

	FVector PlayerLocation = FVector::ZeroVector;

	float PlayerRadius = 0.0f;

	float PlayerHalfHeight = 0.0f;

	FVector PlayerNavLocation = FVector::ZeroVector;

	float GravityZ = 0.0f;

	FJY_NavFlowField FlowField;

	/* 길 표를 마지막으로 만든 때의 플레이어 바닥 위치 — 표의 남은 거리(DistanceToGoal)가 이 점 기준이다 */
	FVector FlowFieldBuiltLocation = FVector::ZeroVector;

	/* 적별로 이번 프레임에 받은 피해 합과 걸 상태이상 — 공격(CombatQuery::ApplyHit)이 쌓고 UJY_MassDamageProcessor가 비운다 */
	TMap<FMassEntityHandle, FJY_PendingMassHit> PendingHitsBuffer;

	/* 공격 수치(적 종류가 같이 쓰는 ConstShared Fragment) 주소별 공격 차례 */
	TMap<const FJY_EnemyAttackParams*, FJY_AttackTokenPool> AttackTokenPools;

	/* 이번 프레임에 쌓인 적 공격 — 공격 태스크가 쌓고 PrePhysics 시작에 비운다 */
	TArray<FJY_PendingEnemyAttack> PendingEnemyAttacks;

	/* 이번 프레임에 죽기 시작한 적 — Dying 태스크가 쌓고 PrePhysics 시작에 비운다 */
	TArray<FJY_PendingEnemyDeath> PendingEnemyDeaths;

	/* 서버·클라 — ReplicationID로 내 엔티티 찾기 */

	TMap<int32, FMassEntityHandle> EntityByReplicationID;
};

/*
 * Processor는 플로우 필드·플레이어 위치를 읽기만 한다 — 바꾸는 건 PrePhysics 시작 알림(게임 스레드)뿐이라 작업 스레드에서 읽어도 된다.
 * 태스크가 쓰는 값(공격 차례·쌓인 공격·살아 있는 수·쌓인 죽음)은 ThreadSafeWrite = false라 쓰는 Processor끼리 동시에 돌지 않는다 (MassProcessorDependencySolver.cpp:1078)
 */
template<>
struct TMassExternalSubsystemTraits<UJY_MassEnemySubsystem> final
{
	enum
	{
		GameThreadOnly = false,
		ThreadSafeWrite = false,
	};
};
