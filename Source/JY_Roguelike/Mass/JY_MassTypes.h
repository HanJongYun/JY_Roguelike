#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "Mass/EntityElementTypes.h"
#include "AI/Navigation/NavigationTypes.h"
#include "Combat/JY_CombatTypes.h"
#include "JY_MassTypes.generated.h"

/* 적이 지금 무엇을 하나 — 서버가 정하고 클라는 표현(모션 고르기)에 쓴다 */
UENUM()
enum class EJY_EnemyState : uint8
{
	/* 막 생겨 예고 중 — 움직이지도 때리지도 않는다 */
	Spawning,

	/* 플레이어를 쫓는다 */
	Chase,

	/* 플레이어 앞에 서서 공격 차례를 기다린다 */
	Wait,

	/* 맞고 움찔하는 중 — 피격 모션이 끝나고 밀림도 멈출 때까지 쫓지 않는다 */
	Hit,

	/* 죽는 중 — 죽는 모션이 끝나면 지워진다. 맞지도 길을 막지도 않는다 */
	Dying,

	/* 공격 차례를 받아 공격하는 중 — 모션의 AttackHit 순간에 판정하고, 모션이 끝나면 잠깐 쉰다 */
	Attack,
};

/* 모션 목록(TP_JY_*)의 칸 순서 — 모든 적이 이 순서로 채운다. 그 적만의 모션은 뒤에 붙인다 */
UENUM()
enum class EJY_EnemyAnimSlot : uint8
{
	Idle,
	Run,

	/* 한 번만 재생 — 공중에 뜬 동안만 되풀이 */
	Hit,

	/* 한 번만 재생 */
	Death,

	/* 한 번만 재생 — 판정 순간에 AttackHit 노티파이를 찍는다 */
	Attack,
};

/* ---------- 서버 → 클라: 복제로 넘기는 데이터 ---------- */

/* 적 1마리 복제 데이터 — 필드별로 바뀐 것만 전송된다 */
USTRUCT()
struct FJY_EnemyState
{
	GENERATED_BODY()

	bool operator==(const FJY_EnemyState& Other) const = default;

	/* 방 기준점(AJY_RoomEnemyNetActor::RoomOrigin)에서 떨어진 위치, 1cm 단위 */
	UPROPERTY()
	FVector_NetQuantize RelativeLocation = FVector::ZeroVector;

	/* 256단계, 1단계 약 1.4도 */
	UPROPERTY()
	uint8 Yaw = 0;

	UPROPERTY()
	EJY_EnemyState State = EJY_EnemyState::Spawning;

	/* 체력 비율 0~255 */
	UPROPERTY()
	uint8 HealthPct = 255;

	/* 보호막 비율 0~255 */
	UPROPERTY()
	uint8 ShieldPct = 0;

	/* 걸린 상태이상 — 비트 번호 = DA_JY_StatusEffectData 목록 번호 */
	UPROPERTY()
	uint8 StatusFlags = 0;

	/* 맞을 때마다 1 증가 */
	UPROPERTY()
	uint8 HitSerial = 0;

	/* 맞고 공중에 떠 있나 */
	UPROPERTY()
	bool bAirborne = false;
};

/* ---------- 서버 전용 ---------- */

/* 서버 엔티티가 자기 복제 데이터(EnemyContainer.Items 원소)를 찾는 번호와 마지막으로 보낸 값 */
USTRUCT()
struct FJY_EnemyLastSentToClientFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY()
	int32 ReplicationID = INDEX_NONE;

	/* 적 종류 — UJY_GameData::EnemyDefinitions 배열 번호. 죽을 때 구슬 확률을 찾는다 */
	UPROPERTY()
	uint8 DefinitionIndex = 0;

	UPROPERTY()
	FJY_EnemyState LastSentState;
};

/* 체력 — 값은 Mass Config의 Assorted Fragments Trait에서 정한다 */
USTRUCT()
struct FJY_EnemyHealthFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	float Current = 1.0f;

	UPROPERTY(EditAnywhere)
	float Max = 1.0f;

	UPROPERTY(EditAnywhere)
	float Shield = 0.0f;

	UPROPERTY(EditAnywhere)
	float ShieldMax = 0.0f;

	/* 직접 피해를 받을 때마다 1 증가 — 255 다음은 0. 상태이상 틱으로는 안 오른다 */
	UPROPERTY()
	uint8 HitSerial = 0;
};

/* 행동 상태와 그 상태가 끝나는 시각 */
USTRUCT()
struct FJY_EnemyBehaviorFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY()
	EJY_EnemyState State = EJY_EnemyState::Spawning;

	/* Spawning이 끝나는 월드 시각 (초) */
	UPROPERTY()
	double SpawningEndSeconds = 0.0;

	/* 플레이어가 이 적의 거리(FJY_EnemyRangeParams) 안에 있나 — 바뀌는 순간 StateTree를 깨운다 */
	UPROPERTY()
	bool bInsideRange = false;

	/* 피격 모션 길이 (초) — 만들 때 모션 목록(TP_JY_*)의 Hit 칸에서 읽는다 */
	UPROPERTY()
	float HitSeconds = 0.0f;

	/* 죽는 모션 길이 (초) — 만들 때 모션 목록(TP_JY_*)의 Death 칸에서 읽는다 */
	UPROPERTY()
	float DeathSeconds = 0.0f;

	/* 공격 모션 길이 (초) — 만들 때 모션 목록(TP_JY_*)의 Attack 칸에서 읽는다 */
	UPROPERTY()
	float AttackSeconds = 0.0f;

	/* 공격 모션 시작부터 판정까지 (초) — 만들 때 Attack 칸 모션의 AttackHit 노티파이 시각을 읽는다 */
	UPROPERTY()
	float AttackHitSeconds = 0.0f;

	/* 공격 1번의 피해 — 만들 때 적 정의(UJY_EnemyDefinition::Attack)에서 읽는다 */
	UPROPERTY()
	float AttackDamage = 0.0f;

	/* 움찔하기가 끝나는 월드 시각 (초) — 또 맞으면 뒤로 밀린다 */
	UPROPERTY()
	double HitEndSeconds = 0.0;

	/* 죽는 모션이 끝나 지워질 월드 시각 (초) */
	UPROPERTY()
	double DeathEndSeconds = 0.0;
};

/* 넉백으로 날아가는 값 (서버) — 처음부터 붙여 두고 bActive로 켜고 끈다. 위치의 Z = 바닥 높이 + Height */
USTRUCT()
struct FJY_EnemyKnockbackFragment : public FMassFragment
{
	GENERATED_BODY()

	/* 날아가는 속도 (cm/s) — Z는 위로 뜨는 속도 */
	UPROPERTY()
	FVector Velocity = FVector::ZeroVector;

	/* 바닥에서 뜬 높이 (cm) */
	UPROPERTY()
	float Height = 0.0f;

	/* 질량 (kg) — 받은 힘 ÷ 질량 = 날아가는 속도. 값은 Mass Config의 JY Enemy Navigation Trait에서 정한다 */
	UPROPERTY()
	float Mass = 1.0f;

	/* 바닥에 붙어 밀릴 때 1초에 줄어드는 속도 (cm/s²). 값은 Mass Config의 JY Enemy Navigation Trait에서 정한다 */
	UPROPERTY()
	float GroundDeceleration = 0.0f;

	/* 밀리는 중 — 바닥에서 멈추면 꺼진다 */
	UPROPERTY()
	bool bActive = false;

	/* 공중에 떠 있나 — 막 띄워져 아직 높이가 0인 프레임도 포함 */
	bool IsAirborne() const { return bActive == true && (Height > 0.0f || Velocity.Z > 0.0f); }
};

/* 적 종류마다 다른 거리 — 값은 Mass Config의 JY Enemy Navigation Trait에서 정한다 */
USTRUCT()
struct FJY_EnemyRangeParams : public FMassConstSharedFragment
{
	GENERATED_BODY()

	/* 플레이어까지 남은 길이 이 값 이하가 되면 거리 안 (cm) */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0.0"))
	float StopDistance = 150.0f;

	/* 거리 안이 된 뒤 StopDistance보다 이만큼 더 멀어져야 거리 밖 (cm) — 경계에서 안팎이 계속 바뀌지 않게 */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0.0"))
	float ResumeMargin = 50.0f;
};

/* 적 종류마다 다른 공격 수치 — 값은 Mass Config의 JY Enemy Attack Trait에서 정한다. 피해량은 적 정의(UJY_EnemyDefinition::Attack) */
USTRUCT()
struct FJY_EnemyAttackParams : public FMassConstSharedFragment
{
	GENERATED_BODY()

	/* 판정 모양 — 적의 앞 방향 기준. 반경은 멈추는 거리(FJY_EnemyRangeParams::StopDistance)보다 커야 닿는다 */
	UPROPERTY(EditAnywhere)
	FJY_HitShape HitShape;

	/* 공격 모션이 끝난 뒤 제자리에 서 있는 시간 (초) — 플레이어가 반격할 틈. 이 사이 플레이어가 멀어지면 바로 쫓는다 */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0.0"))
	float RecoverSeconds = 0.5f;

	/* 이 종류 중 동시에 공격할 수 있는 수 — 나머지는 기다린 순서대로 차례를 받는다 */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "1"))
	int32 MaxAttackers = 3;
};

/* ---------- 클라 전용 ---------- */

/* 복제받은 표시 값 */
USTRUCT()
struct FJY_EnemyVisualFragment : public FMassFragment
{
	GENERATED_BODY()

	UPROPERTY()
	EJY_EnemyState State = EJY_EnemyState::Spawning;

	UPROPERTY()
	uint8 HealthPct = 255;

	UPROPERTY()
	uint8 ShieldPct = 0;

	UPROPERTY()
	uint8 StatusFlags = 0;

	/* 마지막으로 받은 타격 번호 — 움찔하는 중에 또 맞았는지 알아낸다 */
	UPROPERTY()
	uint8 HitSerial = 0;

	/* 공중에 떠 있나 — 피격 모션을 되풀이하고 길막이를 놓지 않는다 */
	UPROPERTY()
	bool bAirborne = false;
};

/* 받은 위치 사이를 채우는 구간 하나 — 출발(받는 순간 그려져 있던 자리) → 도착(받은 서버 자리) */
USTRUCT()
struct FJY_EnemyNetInterpFragment : public FMassFragment
{
	GENERATED_BODY()

	FVector StartLocation = FVector::ZeroVector;

	FVector TargetLocation = FVector::ZeroVector;

	FQuat StartRotation = FQuat::Identity;

	FQuat TargetRotation = FQuat::Identity;

	/* 이 구간을 가는 데 쓸 시간 (초) — 서버가 보낸 시각의 차이 */
	float Duration = 0.0f;

	/* 이 구간에서 지난 시간 (초) — Duration에 닿으면 도착 */
	float Elapsed = 0.0f;

	/* 이 적의 값을 마지막으로 받았을 때의 서버 전송 시각 (초) */
	float LastServerSeconds = 0.0f;
};

/* 적이 밟고 있는 NavMesh 다각형 (서버) — 스폰 때 채우고, 이동하면 갱신. 위치는 Transform 하나에만 둔다 */
USTRUCT()
struct FJY_NavPolyFragment : public FMassFragment
{
	GENERATED_BODY()

	NavNodeRef PolyRef = INVALID_NAVNODEREF;
};

/* ---------- 상태이상 (서버) ---------- */

namespace JY_Mass
{
	/* 적 1마리에 걸 수 있는 상태이상 종류 수 — 복제 값(FJY_EnemyState::StatusFlags)이 uint8 비트 */
	constexpr int32 MaxStatusCount = 8;
}

/* 상태이상 하나의 시각 (월드 시각, 초) */
struct FJY_EnemyStatusSlot
{
	/* 풀리는 시각 */
	double EndSeconds = 0.0;

	/* 다음에 체력을 깎을 시각 */
	double NextTickSeconds = 0.0;

	/* 이 상태의 수치 (화상·독 = 한 틱 피해) — 건 쪽이 계산해 넘긴 값, 다시 걸리면 덮어쓴다 */
	float Magnitude = 0.0f;
};

/* 적에게 걸린 상태이상 — 처음부터 붙여 두고 값으로 켜고 끈다. 번호 = DA_JY_StatusEffectData 목록 번호 */
USTRUCT()
struct FJY_EnemyStatusFragment : public FMassFragment
{
	GENERATED_BODY()

	FJY_EnemyStatusSlot Slots[JY_Mass::MaxStatusCount];

	/* 지금 걸린 상태의 비트 — 그대로 복제 값 StatusFlags가 된다 */
	UPROPERTY()
	uint8 ActiveFlags = 0;
};

/* 적 1마리가 이번 프레임에 받은 것 */
struct FJY_PendingMassHit
{
	/* 직접 피해 합 */
	float Damage = 0.0f;

	/* 걸 상태이상의 비트 */
	uint8 StatusFlags = 0;

	/* 걸 상태이상의 수치 (번호 = 상태이상 번호) — 여러 번 맞으면 큰 것 */
	float StatusMagnitudes[JY_Mass::MaxStatusCount] = {};

	/* 게이지형 상태이상을 채울 수 있는 최대치 (번호 = 상태이상 번호) — 여러 번 맞으면 큰 것 */
	float StatusGaugeLimits[JY_Mass::MaxStatusCount] = {};

	/* 날리는 힘 (XY = 미는 방향 × 힘, Z = 띄우는 힘) — 여러 번 맞으면 마지막 것 */
	FVector KnockbackForce = FVector::ZeroVector;
};
