#pragma once

#include "CoreMinimal.h"
#include "MassStateTreeTypes.h"
#include "JY_MassAttackTask.generated.h"

class UMassSignalSubsystem;
class UJY_MassEnemySubsystem;
struct FJY_EnemyAttackParams;
struct FJY_EnemyBehaviorFragment;
struct FMassDesiredMovementFragment;
struct FMassMoveTargetFragment;
struct FTransformFragment;

/* 적마다 공격을 시작한 시각과 이번 공격의 판정을 이미 넣었는지 */
USTRUCT()
struct FJY_MassAttackTaskInstanceData
{
	GENERATED_BODY()

	UPROPERTY()
	double StartSeconds = 0.0;

	UPROPERTY()
	bool bHitQueued = false;
};

/* 공격 1번 — 선 채로 공격 모션을 틀고, AttackHit 순간에 판정을 넣고, 모션이 끝나면 쉬었다가 끝난다. 나갈 때 공격 차례를 돌려준다 */
USTRUCT(meta = (DisplayName = "JY Mass Attack"))
struct FJY_MassAttackTask : public FMassStateTreeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FJY_MassAttackTaskInstanceData;

protected:
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual void GetDependencies(UE::MassBehavior::FStateTreeDependencyBuilder& Builder) const override;
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

private:
	/* 판정 시각이 지났으면 판정을 넣고, 끝날 때가 됐으면 Succeeded — 아니면 다음 볼 시각에 깨우도록 예약한다 */
	EStateTreeRunStatus UpdateAttack(FStateTreeExecutionContext& Context) const;

private:
	TStateTreeExternalDataHandle<FJY_EnemyBehaviorFragment> BehaviorHandle;
	TStateTreeExternalDataHandle<FJY_EnemyAttackParams> AttackParamsHandle;
	TStateTreeExternalDataHandle<FMassMoveTargetFragment> MoveTargetHandle;
	TStateTreeExternalDataHandle<FTransformFragment> TransformHandle;
	TStateTreeExternalDataHandle<FMassDesiredMovementFragment> DesiredMovementHandle;
	TStateTreeExternalDataHandle<UJY_MassEnemySubsystem> MassEnemySubsystemHandle;
	TStateTreeExternalDataHandle<UMassSignalSubsystem> SignalSubsystemHandle;
};
