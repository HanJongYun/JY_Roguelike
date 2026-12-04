#include "Object/Actions/JY_OfferBlessingAction.h"
#include "Blessing/JY_BlessingChoiceSubsystem.h"
#include "Object/JY_Object.h"
#include "Player/JY_PlayerController.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_OfferBlessingAction)

/* 카드 뽑기·보내기는 축복 선택 서브시스템이 한다 — 여기서는 누가 어느 계열을 받는지만 넘긴다 */
// [Server]
void UJY_OfferBlessingAction::OnServerEnter(AJY_Object* Object) //override
{
	const APawn* User = Cast<APawn>(Object->GetActivationInstigator());
	AJY_PlayerController* PlayerController = User != nullptr ? User->GetController<AJY_PlayerController>() : nullptr;
	if (PlayerController == nullptr)
		return;

	UJY_BlessingChoiceSubsystem* BlessingChoice = GetWorld()->GetSubsystem<UJY_BlessingChoiceSubsystem>();
	BlessingChoice->OfferBlessings(PlayerController, Object->GetElementTag());
}
