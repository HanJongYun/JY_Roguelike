#include "Object/Actions/JY_FadeOutAction.h"
#include "Object/JY_Object.h"
#include "Components/DecalComponent.h"
#include "NiagaraComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_FadeOutAction)

// [Client]
/* 늦게 받은 상태면 흐려지는 연출 없이 바로 끈다 */
void UJY_FadeOutAction::OnClientEnter(AJY_Object* Object, bool bCatchUp) //override
{
	TArray<UActorComponent*> Parts = Object->GetComponentsByTag(UActorComponent::StaticClass(), PartTag);
	for (UActorComponent* Part : Parts)
	{
		UNiagaraComponent* EffectPart = Cast<UNiagaraComponent>(Part);
		if (EffectPart != nullptr)
		{
			if (bCatchUp == true)
			{
				EffectPart->DeactivateImmediate();
				continue;
			}

			EffectPart->Deactivate();
			continue;
		}

		UDecalComponent* DecalPart = Cast<UDecalComponent>(Part);
		if (DecalPart == nullptr)
			continue;

		if (bCatchUp == true)
		{
			DecalPart->SetVisibility(false);
			continue;
		}

		/* 엔진 데칼 흐려짐 — 시간이 다 되면 숨는다 (DecalComponent.h SetFadeOut) */
		DecalPart->SetFadeOut(0.0f, FadeSeconds, false);
	}
}
