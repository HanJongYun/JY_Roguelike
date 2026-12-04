#include "AbilitySystem/Cues/JY_GameplayCueNotify_BlessingVfx.h"
#include "Blessing/JY_OwnedBlessingComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_GameplayCueNotify_BlessingVfx)

// [OwnClient] 스킬이 복제 없이 바로 실행한다 (ExecuteGameplayCue_NonReplicated)
/* 방향은 큐의 Normal — 엔진 Burst 큐와 같은 규칙 (GameplayCueNotifyTypes.cpp:241) */
bool UJY_GameplayCueNotify_BlessingVfx::OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const //override
{
	UNiagaraSystem* Effect = nullptr;
	if (UJY_OwnedBlessingComponent::FindActionEffect(MyTarget, ActionTag, EffectSlotTag, OUT Effect) == false)
	{
		Effect = DefaultEffect;
	}
	if (Effect == nullptr || MyTarget == nullptr)
		return false;

	const FVector SpawnLocation = Parameters.Location;
	const FRotator SpawnRotation = Parameters.Normal.Rotation();
	UNiagaraFunctionLibrary::SpawnSystemAtLocation(MyTarget, Effect, SpawnLocation, SpawnRotation);
	return true;
}
