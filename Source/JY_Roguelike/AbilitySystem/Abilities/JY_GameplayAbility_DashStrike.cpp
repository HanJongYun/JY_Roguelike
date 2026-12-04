#include "AbilitySystem/Abilities/JY_GameplayAbility_DashStrike.h"
#include "Combat/JY_CombatQuerySubsystem.h"
#include "Skill/JY_SkillData.h"
#include "System/JY_GameplayTags.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "GameplayCueManager.h"
#include "MassEntitySubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_GameplayAbility_DashStrike)

namespace JY_DashStrike
{
	/* 확정한 뒤 시간 멈춤 동안 다른 이유(화상 등)로 죽어 사라졌을 수 있다 */
	bool IsTargetAlive(const UWorld* World, const FJY_CombatTarget& Target)
	{
		if (Target.IsMassEnemy() == false)
			return Target.Actor.IsValid();

		const UMassEntitySubsystem* EntitySubsystem = World->GetSubsystem<UMassEntitySubsystem>();
		const FMassEntityManager& EntityManager = EntitySubsystem->GetEntityManager();
		return EntityManager.IsEntityValid(Target.Entity);
	}
}

// [Server] [OwnClient]
void UJY_GameplayAbility_DashStrike::OnSkillStarted() //override
{
	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	StartLocation = AvatarActor->GetActorLocation();
	LockedTargets.Reset();
}

// [Server] [OwnClient]
/* 돌진이 지나간 자리 + 도착한 몸 앞 칼 길이를 벤다 — 원점을 시작 위치로 옮기고 경로 방향으로 뻗은 상자. 벽에 막혀 거의 안 움직였으면 몸 앞 */
FJY_HitShape UJY_GameplayAbility_DashStrike::MakeHitShapeForEvent(int32 EventIndex, FTransform& InOutOrigin) const //override
{
	const FVector CurrentLocation = InOutOrigin.GetLocation();
	const FVector Path = CurrentLocation - StartLocation;
	const FVector Path2D(Path.X, Path.Y, 0.0f);

	FJY_HitShape PathShape;
	PathShape.Type = EJY_HitShapeType::Box;
	PathShape.Width = PathWidth;
	PathShape.Length = Path2D.Size() + FrontReach;

	if (Path2D.IsNearlyZero() == false)
	{
		const FRotator PathRotation = Path2D.Rotation();
		InOutOrigin = FTransform(PathRotation, StartLocation);
	}
	return PathShape;
}

// [Server] [OwnClient]
void UJY_GameplayAbility_DashStrike::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) //override
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	UAbilityTask_WaitGameplayEvent* LockTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, JYGameplayTags::Event_Skill_TargetLock, nullptr, true);
	LockTask->EventReceived.AddDynamic(this, &ThisClass::OnTargetLockEvent);
	LockTask->ReadyForActivation();
}

// [Server] [OwnClient]
/* 서버·조종 클라가 같은 경로 상자로 따로 찾는다 — 표시는 조종 클라 화면만이라 복제하지 않는 큐 */
void UJY_GameplayAbility_DashStrike::OnTargetLockEvent(FGameplayEventData Payload)
{
	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	FTransform PathOrigin = GetAvatarHitOrigin();
	const FJY_HitShape PathShape = MakeHitShapeForEvent(0, OUT PathOrigin);
	const UJY_CombatQuerySubsystem* CombatQuery = GetWorld()->GetSubsystem<UJY_CombatQuerySubsystem>();
	CombatQuery->FindTargets(PathShape, PathOrigin, AvatarActor, OUT LockedTargets);

	if (CurrentActorInfo->IsLocallyControlled() == false || MarkCueTag.IsValid() == false)
		return;

	for (const FJY_CombatTarget& Target : LockedTargets)
	{
		FGameplayCueParameters CueParameters;
		CueParameters.Location = Target.Location;
		UGameplayCueManager::ExecuteGameplayCue_NonReplicated(AvatarActor, MarkCueTag, CueParameters);
	}
}

// [Server] [OwnClient]
/* 한 번에 다 베지 않고 간격을 두어 "탁탁탁" — 피해와 자국이 같은 순간 */
void UJY_GameplayAbility_DashStrike::OnSkillHit() //override
{
	const FJY_SkillEntry& SkillEntry = GetCurrentSkillEntry();
	const FTransform HitOrigin = GetAvatarHitOrigin();
	SpawnHitActors(SkillEntry.HitSpawnActors, SkillEntry.SkillTag, HitOrigin.GetLocation());

	/* 흔들림은 적 수와 상관없이 칼 넣는 순간 한 번 — 적마다 베는 아래에서는 빼고 부른다 */
	if (CurrentActorInfo->IsLocallyControlled() == true && LockedTargets.Num() > 0 && SkillEntry.HitCameraShake != nullptr)
	{
		APlayerCameraManager* CameraManager = CurrentActorInfo->PlayerController->PlayerCameraManager;
		CameraManager->StartCameraShake(SkillEntry.HitCameraShake);
	}

	NextTargetIndex = 0;
	HitNextLockedTarget();
}

// [Server] [OwnClient]
/* 베는 동안 시간 멈춤이 이어지거나 풀린다 — 월드 타이머는 전체 시간을 따라 매번 주인 시간 배율로 나눠 다시 건다 */
void UJY_GameplayAbility_DashStrike::HitNextLockedTarget()
{
	UWorld* World = GetWorld();
	if (NextTargetIndex >= LockedTargets.Num())
		return;

	const FJY_CombatTarget& Target = LockedTargets[NextTargetIndex];
	++NextTargetIndex;

	if (NextTargetIndex < LockedTargets.Num())
	{
		const AActor* AvatarActor = GetAvatarActorFromActorInfo();
		const float TimerSeconds = HitInterval / AvatarActor->CustomTimeDilation;
		World->GetTimerManager().SetTimer(HitTimerHandle, this, &ThisClass::HitNextLockedTarget, TimerSeconds, false);
	}
	if (JY_DashStrike::IsTargetAlive(World, Target) == false)
		return;

	const FJY_SkillEntry& SkillEntry = GetCurrentSkillEntry();
	const TConstArrayView<FJY_CombatTarget> SingleTarget(&Target, 1);
	ApplyHitToTargets(SingleTarget, StartLocation, SkillEntry.ActionMultiplier, SkillEntry.SkillTag, SkillEntry.KnockbackSpeed, SkillEntry.KnockbackForce, SkillEntry.KnockbackLiftForce, SkillEntry.HitCueTag, nullptr);
	SpawnHitActors(SkillEntry.TargetSpawnActors, SkillEntry.SkillTag, Target.Location);

	if (CurrentActorInfo->IsLocallyControlled() == false || SlashCueTag.IsValid() == false)
		return;

	/* 자국 방향은 적마다 무작위 — 같은 방향이 겹치면 한 번 벤 것처럼 보인다 */
	const float RandomYaw = FMath::FRandRange(0.0f, 360.0f);
	const FRotator RandomRotation(0.0f, RandomYaw, 0.0f);
	FGameplayCueParameters CueParameters;
	CueParameters.Location = Target.Location;
	CueParameters.Normal = RandomRotation.Vector();
	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	UGameplayCueManager::ExecuteGameplayCue_NonReplicated(AvatarActor, SlashCueTag, CueParameters);
}

// [Server] [OwnClient]
/* 베는 도중 이동으로 캔슬해도 확정한 적은 다 맞는다 — 남은 적을 한 번에 */
void UJY_GameplayAbility_DashStrike::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) //override
{
	FTimerManager& TimerManager = GetWorld()->GetTimerManager();
	if (TimerManager.IsTimerActive(HitTimerHandle) == true)
	{
		TimerManager.ClearTimer(HitTimerHandle);
		while (NextTargetIndex < LockedTargets.Num())
		{
			HitNextLockedTarget();
		}
		TimerManager.ClearTimer(HitTimerHandle);
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
