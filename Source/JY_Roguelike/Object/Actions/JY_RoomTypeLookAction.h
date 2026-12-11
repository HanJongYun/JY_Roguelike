#pragma once

#include "CoreMinimal.h"
#include "Object/JY_Action.h"
#include "GameplayTagContainer.h"
#include "JY_RoomTypeLookAction.generated.h"

/* 출구 문이 가는 방 종류(상점 등)에 맞는 부품을 켠다 */
UCLASS(meta = (DisplayName = "Room Type Look"))
class UJY_RoomTypeLookAction : public UJY_Action
{
	GENERATED_BODY()

public:
	virtual void OnClientEnter(AJY_Object* Object, bool bCatchUp) override;

private:
	/* 설정값 */

	/* 방 종류 (Room.Type.*) → 켤 부품의 Component Tags. BP에 꺼 둔(Auto Activate 끔) 구슬 */
	UPROPERTY(EditAnywhere, Category = "JY|RoomTypeLook", Meta = (Categories = "Room.Type"))
	TMap<FGameplayTag, FName> RoomTypePartTags;
};
