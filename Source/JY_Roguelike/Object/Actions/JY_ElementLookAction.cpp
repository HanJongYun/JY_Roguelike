#include "Object/Actions/JY_ElementLookAction.h"
#include "Object/JY_Object.h"
#include "Components/DecalComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_ElementLookAction)

// [Client]
/* 늦게 받은 상태여도 모습은 맞춘다 — 영역이 남아 있는 동안 보여야 한다. 끌 때는 Fade Out이 같은 부품을 서서히 끈다 */
void UJY_ElementLookAction::OnClientEnter(AJY_Object* Object, bool bCatchUp) //override
{
	const FJY_ElementLook* ElementLook = ElementLooks.Find(Object->GetElementTag());
	const FJY_ElementLook& Look = ElementLook != nullptr ? *ElementLook : DefaultLook;

	UDecalComponent* RingPart = FindPart<UDecalComponent>(Object, RingPartTag);
	if (RingPart != nullptr)
	{
		UMaterialInstanceDynamic* RingMaterial = RingPart->CreateDynamicMaterialInstance();
		RingMaterial->SetVectorParameterValue(ColorParameterName, Look.RingColor);
	}

	if (Look.EffectPartTag.IsNone() == true)
		return;

	TArray<UActorComponent*> EffectParts = Object->GetComponentsByTag(UNiagaraComponent::StaticClass(), Look.EffectPartTag);
	for (UActorComponent* EffectPart : EffectParts)
	{
		EffectPart->Activate(true);
	}
}
