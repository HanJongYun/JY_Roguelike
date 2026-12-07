#include "Mass/Behavior/JY_MassWaitTask.h"

#include "Mass/Core/JY_MassEnemySubsystem.h"
#include "Mass/JY_MassTypes.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "MassNavigationFragments.h"
#include "MassStateTreeDependency.h"
#include "MassStateTreeExecutionContext.h"
#include "StateTreeLinker.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_MassWaitTask)

bool FJY_MassWaitTask::Link(FStateTreeLinker& Linker) //override
{
	Linker.LinkExternalData(BehaviorHandle);
	Linker.LinkExternalData(MoveTargetHandle);
	Linker.LinkExternalData(TransformHandle);
	Linker.LinkExternalData(DesiredMovementHandle);
	Linker.LinkExternalData(AttackParamsHandle);
	Linker.LinkExternalData(MassEnemySubsystemHandle);
	return true;
}

void FJY_MassWaitTask::GetDependencies(UE::MassBehavior::FStateTreeDependencyBuilder& Builder) const //override
{
	Builder.AddReadWrite(BehaviorHandle);
	Builder.AddReadWrite(MoveTargetHandle);
	Builder.AddReadOnly(TransformHandle);
	Builder.AddReadWrite(DesiredMovementHandle);
	Builder.AddReadOnly(AttackParamsHandle);
	Builder.AddReadWrite(MassEnemySubsystemHandle);
}

/* 엔진 서기 Task와 같은 값 — 갈 곳을 지금 자리로, 동작을 서기로 (MassNavMeshStandTask.cpp:42) */
// [Server]
EStateTreeRunStatus FJY_MassWaitTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const //override
{
	FJY_EnemyBehaviorFragment& Behavior = Context.GetExternalData(BehaviorHandle);
	Behavior.State = EJY_EnemyState::Wait;

	const FTransformFragment& TransformFragment = Context.GetExternalData(TransformHandle);
	FMassMoveTargetFragment& MoveTarget = Context.GetExternalData(MoveTargetHandle);
	const UWorld* World = Context.GetWorld();
	MoveTarget.CreateNewAction(EMassMovementAction::Stand, *World);
	MoveTarget.Center = TransformFragment.GetTransform().GetLocation();
	MoveTarget.DistanceToGoal = 0.0f;
	MoveTarget.DesiredSpeed.Set(0.0f);
	MoveTarget.IntentAtGoal = EMassMovementAction::Stand;

	/* 엔진 서기 조향은 갈 곳 근처에서 힘을 주지 않아 달리던 속도가 그대로 남는다 (MassSteeringProcessors.cpp:316·349) — 여기서 0으로 만들어야 미끄러지지 않는다 */
	FMassDesiredMovementFragment& DesiredMovement = Context.GetExternalData(DesiredMovementHandle);
	DesiredMovement.DesiredVelocity = FVector::ZeroVector;

	/* 차례는 서브시스템이 다음 PrePhysics 시작에 기다린 순서대로 주고, 받은 적을 깨운다 — 그때 Tick에서 확인한다 */
	FMassStateTreeExecutionContext& MassStateTreeContext = static_cast<FMassStateTreeExecutionContext&>(Context);
	const FJY_EnemyAttackParams& AttackParams = Context.GetExternalData(AttackParamsHandle);
	UJY_MassEnemySubsystem& MassEnemySubsystem = Context.GetExternalData(MassEnemySubsystemHandle);
	MassEnemySubsystem.EnterAttackQueue(MassStateTreeContext.GetEntity(), AttackParams);

	return EStateTreeRunStatus::Running;
}

/*
 * 차례를 받고 공격으로 가든, 거리 밖·피격·죽음으로 나가든 줄에서 빠지고 받은 차례도 돌려준다.
 * 공격으로 갈 때는 FJY_MassAttackTask가 들어오며 바로 다시 쥔다
 */
// [Server]
void FJY_MassWaitTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const //override
{
	FMassStateTreeExecutionContext& MassStateTreeContext = static_cast<FMassStateTreeExecutionContext&>(Context);
	const FJY_EnemyAttackParams& AttackParams = Context.GetExternalData(AttackParamsHandle);
	UJY_MassEnemySubsystem& MassEnemySubsystem = Context.GetExternalData(MassEnemySubsystemHandle);
	MassEnemySubsystem.LeaveAttackQueue(MassStateTreeContext.GetEntity(), AttackParams);
}

/* Mass StateTree는 깨워졌을 때만 Tick이 불린다 — 차례를 받았을 때 서브시스템이 깨운다. 다른 신호로 깨면 아직 Running */
// [Server]
EStateTreeRunStatus FJY_MassWaitTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const //override
{
	FMassStateTreeExecutionContext& MassStateTreeContext = static_cast<FMassStateTreeExecutionContext&>(Context);
	const FJY_EnemyAttackParams& AttackParams = Context.GetExternalData(AttackParamsHandle);
	const UJY_MassEnemySubsystem& MassEnemySubsystem = Context.GetExternalData(MassEnemySubsystemHandle);
	if (MassEnemySubsystem.HasAttackToken(MassStateTreeContext.GetEntity(), AttackParams) == true)
		return EStateTreeRunStatus::Succeeded;

	return EStateTreeRunStatus::Running;
}
