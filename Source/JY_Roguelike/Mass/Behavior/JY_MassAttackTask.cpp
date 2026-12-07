#include "Mass/Behavior/JY_MassAttackTask.h"

#include "Mass/Core/JY_MassEnemySubsystem.h"
#include "Mass/JY_MassStateTreeWake.h"
#include "Mass/JY_MassTypes.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "MassNavigationFragments.h"
#include "MassSignalSubsystem.h"
#include "MassStateTreeDependency.h"
#include "MassStateTreeExecutionContext.h"
#include "StateTreeLinker.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_MassAttackTask)

namespace JY_MassAttackTask
{
	/* 예약 신호가 볼 시각보다 아주 조금 일찍 오면 다시 기다리게 되므로 조금 늦춰 깨운다 (FJY_MassHitTask와 같은 값) */
	constexpr float WakeDelayPaddingSeconds = 0.01f;
}

bool FJY_MassAttackTask::Link(FStateTreeLinker& Linker) //override
{
	Linker.LinkExternalData(BehaviorHandle);
	Linker.LinkExternalData(AttackParamsHandle);
	Linker.LinkExternalData(MoveTargetHandle);
	Linker.LinkExternalData(TransformHandle);
	Linker.LinkExternalData(DesiredMovementHandle);
	Linker.LinkExternalData(MassEnemySubsystemHandle);
	Linker.LinkExternalData(SignalSubsystemHandle);
	return true;
}

void FJY_MassAttackTask::GetDependencies(UE::MassBehavior::FStateTreeDependencyBuilder& Builder) const //override
{
	Builder.AddReadWrite(BehaviorHandle);
	Builder.AddReadOnly(AttackParamsHandle);
	Builder.AddReadWrite(MoveTargetHandle);
	Builder.AddReadOnly(TransformHandle);
	Builder.AddReadWrite(DesiredMovementHandle);
	Builder.AddReadWrite(MassEnemySubsystemHandle);
	Builder.AddReadWrite(SignalSubsystemHandle);
}

/* 서 있는 적과 같은 값으로 세운다 (FJY_MassWaitTask) — 방향은 쫓아오며 이미 플레이어 쪽이라 돌리지 않는다 */
// [Server]
EStateTreeRunStatus FJY_MassAttackTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const //override
{
	FJY_EnemyBehaviorFragment& Behavior = Context.GetExternalData(BehaviorHandle);
	Behavior.State = EJY_EnemyState::Attack;

	const FTransformFragment& TransformFragment = Context.GetExternalData(TransformHandle);
	FMassMoveTargetFragment& MoveTarget = Context.GetExternalData(MoveTargetHandle);
	const UWorld* World = Context.GetWorld();
	MoveTarget.CreateNewAction(EMassMovementAction::Stand, *World);
	MoveTarget.Center = TransformFragment.GetTransform().GetLocation();
	MoveTarget.DistanceToGoal = 0.0f;
	MoveTarget.DesiredSpeed.Set(0.0f);
	MoveTarget.IntentAtGoal = EMassMovementAction::Stand;

	FMassDesiredMovementFragment& DesiredMovement = Context.GetExternalData(DesiredMovementHandle);
	DesiredMovement.DesiredVelocity = FVector::ZeroVector;

	/* 바로 전 Wait 태스크가 나가며 돌려준 차례를 다시 쥔다 — 차례는 PrePhysics 시작(게임 스레드)에만 나눠 주므로 그 사이 남이 가져가지 않는다 */
	FMassStateTreeExecutionContext& MassStateTreeContext = static_cast<FMassStateTreeExecutionContext&>(Context);
	const FJY_EnemyAttackParams& AttackParams = Context.GetExternalData(AttackParamsHandle);
	UJY_MassEnemySubsystem& MassEnemySubsystem = Context.GetExternalData(MassEnemySubsystemHandle);
	MassEnemySubsystem.TakeAttackToken(MassStateTreeContext.GetEntity(), AttackParams);

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	InstanceData.StartSeconds = World->GetTimeSeconds();
	InstanceData.bHitQueued = false;

	return UpdateAttack(Context);
}

/* 끝남·맞아서 끊김·죽음 모두 여기를 지난다 */
// [Server]
void FJY_MassAttackTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const //override
{
	FMassStateTreeExecutionContext& MassStateTreeContext = static_cast<FMassStateTreeExecutionContext&>(Context);
	const FJY_EnemyAttackParams& AttackParams = Context.GetExternalData(AttackParamsHandle);
	UJY_MassEnemySubsystem& MassEnemySubsystem = Context.GetExternalData(MassEnemySubsystemHandle);
	MassEnemySubsystem.ReleaseAttackToken(MassStateTreeContext.GetEntity(), AttackParams);
}

/* Mass StateTree는 깨워졌을 때만 Tick이 불린다 — 예약한 신호나, 플레이어가 거리 밖으로 나가 길 Processor가 깨웠을 때 */
// [Server]
EStateTreeRunStatus FJY_MassAttackTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const //override
{
	return UpdateAttack(Context);
}

/* 깨운 신호를 믿지 않고 지난 시간으로 판단한다 — 다른 신호로 일찍 깨거나 프레임 단위로 늦게 깨도 판정은 한 번, 제때 */
// [Server]
EStateTreeRunStatus FJY_MassAttackTask::UpdateAttack(FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	const FJY_EnemyBehaviorFragment& Behavior = Context.GetExternalData(BehaviorHandle);
	const FJY_EnemyAttackParams& AttackParams = Context.GetExternalData(AttackParamsHandle);
	const UWorld* World = Context.GetWorld();
	const float ElapsedSeconds = static_cast<float>(World->GetTimeSeconds() - InstanceData.StartSeconds);

	/* 판정은 작업 스레드일 수 있어 넣기만 한다 — 플레이어 피해(GAS)는 서브시스템이 게임 스레드에서 준다 */
	if (InstanceData.bHitQueued == false && ElapsedSeconds >= Behavior.AttackHitSeconds)
	{
		const FTransformFragment& TransformFragment = Context.GetExternalData(TransformHandle);
		FJY_PendingEnemyAttack PendingAttack;
		PendingAttack.Origin = TransformFragment.GetTransform();
		PendingAttack.HitShape = AttackParams.HitShape;
		PendingAttack.Damage = Behavior.AttackDamage;

		UJY_MassEnemySubsystem& MassEnemySubsystem = Context.GetExternalData(MassEnemySubsystemHandle);
		MassEnemySubsystem.AddPendingEnemyAttack(PendingAttack);
		InstanceData.bHitQueued = true;
	}

	/* 모션이 끝난 뒤 쉬는 동안 플레이어가 멀어졌으면 바로 쫓는다 */
	const bool bAnimationEnded = ElapsedSeconds >= Behavior.AttackSeconds;
	if (bAnimationEnded == true && Behavior.bInsideRange == false)
		return EStateTreeRunStatus::Succeeded;

	const float EndSeconds = Behavior.AttackSeconds + AttackParams.RecoverSeconds;
	if (ElapsedSeconds >= EndSeconds)
		return EStateTreeRunStatus::Succeeded;

	/* 다음에 볼 시각: 판정 전이면 판정, 모션 중이면 모션 끝(그새 멀어졌는지 보려고), 쉬는 중이면 쉬기 끝 */
	float NextCheckSeconds = EndSeconds;
	if (InstanceData.bHitQueued == false)
	{
		NextCheckSeconds = Behavior.AttackHitSeconds;
	}
	else if (bAnimationEnded == false)
	{
		NextCheckSeconds = Behavior.AttackSeconds;
	}

	FMassStateTreeExecutionContext& MassStateTreeContext = static_cast<FMassStateTreeExecutionContext&>(Context);
	UMassSignalSubsystem& SignalSubsystem = Context.GetExternalData(SignalSubsystemHandle);
	const float WakeDelaySeconds = NextCheckSeconds - ElapsedSeconds + JY_MassAttackTask::WakeDelayPaddingSeconds;
	JY_MassStateTreeWake::WakeEntityAfterDelay(MassStateTreeContext.GetMassEntityExecutionContext(), SignalSubsystem, MassStateTreeContext.GetEntity(), WakeDelaySeconds);

	return EStateTreeRunStatus::Running;
}
