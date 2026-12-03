#include "Object/Actions/JY_AreaBuffAction.h"
#include "Object/JY_Object.h"
#include "Combat/JY_CombatQuerySubsystem.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameplayEffect.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_AreaBuffAction)

// [Server]
/* 겹침 이벤트 대신 간격 확인 — 판정을 공격·함정과 같은 FindEnvironmentTargets 하나로 맞춘다 */
void UJY_AreaBuffAction::OnServerEnter(AJY_Object* Object) //override
{
	OwnerObject = Object;
	RefreshBuffTargets();
	GetWorld()->GetTimerManager().SetTimer(CheckTimerHandle, this, &ThisClass::RefreshBuffTargets, CheckIntervalSeconds, true);
}

// [Server]
void UJY_AreaBuffAction::OnServerExit(AJY_Object* Object) //override
{
	GetWorld()->GetTimerManager().ClearTimer(CheckTimerHandle);
	RemoveAllBuffs();
}

// [Server]
void UJY_AreaBuffAction::RefreshBuffTargets()
{
	AJY_Object* Object = OwnerObject.Get();
	if (Object == nullptr || BuffEffect == nullptr)
		return;

	const FRotator YawRotation(0.0f, Object->GetActorRotation().Yaw, 0.0f);
	const FTransform HitOrigin(YawRotation, Object->GetActorLocation());
	const UJY_CombatQuerySubsystem* CombatQuery = GetWorld()->GetSubsystem<UJY_CombatQuerySubsystem>();
	TArray<FJY_CombatTarget> Targets;
	CombatQuery->FindEnvironmentTargets(HitShape, HitOrigin, Object, OUT Targets);

	TSet<TWeakObjectPtr<APawn>> InsidePlayers;
	for (const FJY_CombatTarget& Target : Targets)
	{
		APawn* TargetPawn = Cast<APawn>(Target.Actor.Get());
		if (TargetPawn == nullptr || TargetPawn->IsPlayerControlled() == false)
			continue;

		InsidePlayers.Add(TargetPawn);
		if (BuffHandles.Contains(TargetPawn) == true)
			continue;

		UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(TargetPawn);
		if (TargetASC == nullptr)
			continue;

		const FGameplayEffectContextHandle EffectContext = TargetASC->MakeEffectContext();
		const FActiveGameplayEffectHandle BuffHandle = TargetASC->ApplyGameplayEffectToSelf(BuffEffect.GetDefaultObject(), 1.0f, EffectContext);
		BuffHandles.Add(TargetPawn, BuffHandle);
	}

	for (auto It = BuffHandles.CreateIterator(); It; ++It)
	{
		if (InsidePlayers.Contains(It.Key()) == true)
			continue;

		/* 죽어서 사라진 플레이어는 GE도 ASC(PlayerState)에 남아 있어 핸들로 뗀다 */
		UAbilitySystemComponent* OwnerASC = It.Value().GetOwningAbilitySystemComponent();
		if (OwnerASC != nullptr)
		{
			OwnerASC->RemoveActiveGameplayEffect(It.Value());
		}
		It.RemoveCurrent();
	}
}

// [Server]
void UJY_AreaBuffAction::RemoveAllBuffs()
{
	for (const TPair<TWeakObjectPtr<APawn>, FActiveGameplayEffectHandle>& BuffPair : BuffHandles)
	{
		UAbilitySystemComponent* OwnerASC = BuffPair.Value.GetOwningAbilitySystemComponent();
		if (OwnerASC != nullptr)
		{
			OwnerASC->RemoveActiveGameplayEffect(BuffPair.Value);
		}
	}
	BuffHandles.Reset();
}
