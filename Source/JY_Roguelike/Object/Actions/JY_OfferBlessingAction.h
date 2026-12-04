#pragma once

#include "CoreMinimal.h"
#include "Object/JY_Action.h"
#include "JY_OfferBlessingAction.generated.h"

/* 물체를 쓴 플레이어에게 물체 속성 계열의 축복 3택1을 낸다 (방 보상 물체) */
UCLASS(meta = (DisplayName = "Offer Blessing"))
class UJY_OfferBlessingAction : public UJY_Action
{
	GENERATED_BODY()

public:
	virtual void OnServerEnter(AJY_Object* Object) override;
};
