#include "Object/Actions/JY_RoomTypeLookAction.h"
#include "Object/JY_Object.h"
#include "Room/JY_RoomExitComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_RoomTypeLookAction)

/* 방 종류는 문 상태와 같은 복제에 실려 와서 여기서 이미 안다 */
// [Client]
void UJY_RoomTypeLookAction::OnClientEnter(AJY_Object* Object, bool bCatchUp) //override
{
	const UJY_RoomExitComponent* ExitComponent = Object->FindComponentByClass<UJY_RoomExitComponent>();
	if (ensureMsgf(ExitComponent != nullptr, TEXT("%s: 방 종류 모습을 넣었는데 출구 부품이 없음"), *Object->GetName()) == false)
		return;

	const FName* PartTag = RoomTypePartTags.Find(ExitComponent->GetNextRoomType());
	if (PartTag == nullptr)
		return;

	TArray<UActorComponent*> Parts = Object->GetComponentsByTag(USceneComponent::StaticClass(), *PartTag);
	for (UActorComponent* Part : Parts)
	{
		USceneComponent* ScenePart = CastChecked<USceneComponent>(Part);
		ScenePart->SetVisibility(true);
		ScenePart->Activate(true);
	}
}
