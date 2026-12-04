#include "Object/Actions/JY_ElementLookAction.h"
#include "Object/JY_InteractableComponent.h"
#include "Object/JY_Object.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_ElementLookAction)

// [Client]
/* 늦게 받은 상태여도 모습은 맞춘다 — 영역이 남아 있는 동안 보여야 한다. 끌 때는 Fade Out이 같은 부품을 서서히 끈다 */
void UJY_ElementLookAction::OnClientEnter(AJY_Object* Object, bool bCatchUp) //override
{
	const FJY_ElementLook* ElementLook = ElementLooks.Find(Object->GetElementTag());
	const FJY_ElementLook& Look = ElementLook != nullptr ? *ElementLook : DefaultLook;
	if (Look.InteractionName.IsEmpty() == false)
	{
		UJY_InteractableComponent* InteractableComponent = Object->FindComponentByClass<UJY_InteractableComponent>();
		if (ensureMsgf(InteractableComponent != nullptr, TEXT("%s: 안내문 이름을 정했는데 발동 범위 부품이 없음"), *Object->GetName()) == true)
		{
			InteractableComponent->SetDisplayName(Look.InteractionName);
		}
	}

	if (Look.EffectPartTag.IsNone() == true)
		return;

	/* 이펙트는 Activate로, 문양·조명처럼 켜고 끄는 게 없는 부품은 보이게 해서 켠다 */
	TArray<UActorComponent*> EffectParts = Object->GetComponentsByTag(USceneComponent::StaticClass(), Look.EffectPartTag);
	for (UActorComponent* EffectPart : EffectParts)
	{
		USceneComponent* ScenePart = CastChecked<USceneComponent>(EffectPart);
		ScenePart->SetVisibility(true);
		ScenePart->Activate(true);
	}
}
