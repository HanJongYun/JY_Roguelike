#include "Room/JY_RoomRewardSubsystem.h"
#include "Room/JY_RoomData.h"
#include "Room/JY_RoomExitComponent.h"
#include "Blessing/JY_BlessingChoiceSubsystem.h"
#include "Blessing/JY_BlessingData.h"
#include "Object/JY_Object.h"
#include "Player/JY_PlayerController.h"
#include "System/JY_AssetManager.h"
#include "System/JY_GameData.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "NavigationSystem.h"
#include "TimerManager.h"
#include "Algo/RandomShuffle.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_RoomRewardSubsystem)

bool UJY_RoomRewardSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const //override
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

/* 구독할 방 흐름·축복 선택이 먼저 만들어져 있게 한다 */
void UJY_RoomRewardSubsystem::Initialize(FSubsystemCollectionBase& Collection) //override
{
	Super::Initialize(Collection);

	Collection.InitializeDependency<UJY_RoomFlowSubsystem>();
	Collection.InitializeDependency<UJY_BlessingChoiceSubsystem>();
}

/* 두 알림 모두 서버에서만 오므로 클라는 구독하지 않는다 */
// [Server]
void UJY_RoomRewardSubsystem::OnWorldBeginPlay(UWorld& InWorld) //override
{
	Super::OnWorldBeginPlay(InWorld);

	if (InWorld.GetNetMode() == NM_Client)
		return;

	UJY_RoomFlowSubsystem* RoomFlow = InWorld.GetSubsystem<UJY_RoomFlowSubsystem>();
	RoomFlow->OnRoomPhaseChanged.AddUObject(this, &ThisClass::HandleRoomPhaseChanged);

	UJY_BlessingChoiceSubsystem* BlessingChoice = InWorld.GetSubsystem<UJY_BlessingChoiceSubsystem>();
	BlessingChoice->OnBlessingChosen.AddUObject(this, &ThisClass::HandleBlessingChosen);
}

// [Server]
void UJY_RoomRewardSubsystem::HandleRoomPhaseChanged(const ULevel* RoomLevel, EJY_RoomPhase NewPhase)
{
	/* 새 방에 들어왔거나 문이 열림 — 지난 방에서 안 받은 보상이 따라오지 않게 */
	if (NewPhase != EJY_RoomPhase::Reward)
	{
		DestroyRewardObject();
		return;
	}

	if (SpawnBlessingReward() == true)
		return;

	/*
	 * 줄 것이 없으면 문을 바로 연다.
	 * 지금은 단계 알림을 돌리는 중이라 다음 틱에 — 여기서 바로 바꾸면 뒤에 듣는 문이 "열림" 다음에 "보상"을 받아 다시 잠긴다
	 */
	FTimerManager& TimerManager = GetWorld()->GetTimerManager();
	FinishRewardTimerHandle = TimerManager.SetTimerForNextTick(this, &ThisClass::FinishRoomReward);
}

/* 치트(JYOfferBlessing)로 연 3택1은 보상 물체가 없다 — 그때는 문을 건드리지 않는다 */
// [Server]
void UJY_RoomRewardSubsystem::HandleBlessingChosen(AJY_PlayerController* PlayerController)
{
	if (RewardObject.IsValid() == false)
		return;

	DestroyRewardObject();
	FinishRoomReward();
}

// [Server]
bool UJY_RoomRewardSubsystem::SpawnBlessingReward()
{
	UWorld* World = GetWorld();
	const AJY_PlayerController* PlayerController = Cast<AJY_PlayerController>(World->GetFirstPlayerController());
	if (PlayerController == nullptr)
		return false;

	/* 지나온 문의 계열을 먼저 — 그새 카드가 다 떨어졌으면 무작위 */
	const UJY_BlessingChoiceSubsystem* BlessingChoice = World->GetSubsystem<UJY_BlessingChoiceSubsystem>();
	const bool bUseDoorElement = NextRewardElementTag.IsValid() == true && BlessingChoice->HasBlessingToOffer(PlayerController, NextRewardElementTag) == true;
	const FGameplayTag ElementTag = bUseDoorElement == true ? NextRewardElementTag : PickRewardElementTag(*PlayerController);
	NextRewardElementTag = FGameplayTag();
	if (ElementTag.IsValid() == false)
		return false;

	const UJY_GameData* GameData = UJY_AssetManager::Get().GetGameData();
	if (ensureMsgf(GameData->BlessingRewardObjectClass != nullptr, TEXT("DA_JY_GameData에 BlessingRewardObjectClass가 없음")) == false)
		return false;

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FTransform RewardTransform(FindRewardLocation(*PlayerController));
	AJY_Object* SpawnedObject = World->SpawnActor<AJY_Object>(GameData->BlessingRewardObjectClass, RewardTransform, SpawnParameters);

	/* 만든 프레임 안에 정하면 첫 복제에 함께 실려, 클라는 모습 Action을 실행할 때 이미 계열을 안다 */
	SpawnedObject->SetElementTag(ElementTag);
	RewardObject = SpawnedObject;
	return true;
}

// [Server]
FGameplayTag UJY_RoomRewardSubsystem::PickRewardElementTag(const AJY_PlayerController& PlayerController) const
{
	const TArray<FGameplayTag> ElementTags = FindOfferableElementTags(PlayerController);
	if (ElementTags.IsEmpty() == true)
		return FGameplayTag();

	const int32 PickIndex = FMath::RandRange(0, ElementTags.Num() - 1);
	return ElementTags[PickIndex];
}

/* 계열 목록은 축복 표에 있는 것 그대로 — 계열이 늘면 표에 줄만 더한다 */
// [Server]
TArray<FGameplayTag> UJY_RoomRewardSubsystem::FindOfferableElementTags(const AJY_PlayerController& PlayerController) const
{
	const UJY_BlessingData* BlessingData = UJY_AssetManager::Get().GetBlessingData();
	const UJY_BlessingChoiceSubsystem* BlessingChoice = GetWorld()->GetSubsystem<UJY_BlessingChoiceSubsystem>();

	/* 전부 최대 레벨인 계열을 뽑으면 물체를 써도 카드가 안 뜬다 */
	TArray<FGameplayTag> ElementTags;
	for (const FJY_BlessingEntry& BlessingEntry : BlessingData->Blessings)
	{
		if (ElementTags.Contains(BlessingEntry.ElementTag) == true)
			continue;

		if (BlessingChoice->HasBlessingToOffer(&PlayerController, BlessingEntry.ElementTag) == true)
		{
			ElementTags.Add(BlessingEntry.ElementTag);
		}
	}
	return ElementTags;
}

/*
 * 방을 깬 자리에서 바로 보이게 플레이어 앞에 놓는다 — 고정 지점은 화면 밖일 수 있다.
 * 앞 자리가 네비메시 밖이거나 사이에 벽이 있으면 발밑에 놓는다
 */
// [Server]
FVector UJY_RoomRewardSubsystem::FindRewardLocation(const AJY_PlayerController& PlayerController) const
{
	const APawn* Pawn = PlayerController.GetPawn();
	if (Pawn == nullptr)
	{
		const UJY_RoomFlowSubsystem* RoomFlow = GetWorld()->GetSubsystem<UJY_RoomFlowSubsystem>();
		return RoomFlow->GetCurrentRoomStartLocation();
	}

	/* 물체 원점은 바닥이다 — 폰 위치(캡슐 가운데)가 아니라 발 위치를 쓴다 */
	const FVector FeetLocation = Pawn->GetNavAgentLocation();
	UWorld* World = GetWorld();
	const UNavigationSystemV1* NavigationSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);

	FNavLocation FeetNavLocation;
	if (NavigationSystem == nullptr || NavigationSystem->ProjectPointToNavigation(FeetLocation, OUT FeetNavLocation) == false)
		return FeetLocation;

	const UJY_GameData* GameData = UJY_AssetManager::Get().GetGameData();
	const FVector Forward = Pawn->GetActorForwardVector().GetSafeNormal2D();
	const FVector FrontLocation = FeetNavLocation.Location + Forward * GameData->RewardSpawnDistance;

	FNavLocation FrontNavLocation;
	if (NavigationSystem->ProjectPointToNavigation(FrontLocation, OUT FrontNavLocation) == false)
		return FeetNavLocation.Location;

	/* true = 네비메시 경계(벽)에 막힘 */
	FVector HitLocation;
	if (UNavigationSystemV1::NavigationRaycast(World, FeetNavLocation.Location, FrontNavLocation.Location, OUT HitLocation) == true)
		return FeetNavLocation.Location;

	return FrontNavLocation.Location;
}

/* 문이 열리기 전에 문양부터 — 열린 문에 문양이 늦게 뜨지 않게 */
// [Server]
void UJY_RoomRewardSubsystem::FinishRoomReward()
{
	UWorld* World = GetWorld();
	const AJY_PlayerController* PlayerController = Cast<AJY_PlayerController>(World->GetFirstPlayerController());
	if (PlayerController != nullptr)
	{
		AssignDoorElements(*PlayerController);
	}

	UJY_RoomFlowSubsystem* RoomFlow = World->GetSubsystem<UJY_RoomFlowSubsystem>();
	RoomFlow->FinishRoomReward();
}

/* 다음 칸이 전투 방이면 문마다 다른 계열 구슬, 아니면(상점 등) 문 하나만 열고 그 방 종류 구슬 */
// [Server]
void UJY_RoomRewardSubsystem::AssignDoorElements(const AJY_PlayerController& PlayerController)
{
	const UJY_RoomFlowSubsystem* RoomFlow = GetWorld()->GetSubsystem<UJY_RoomFlowSubsystem>();
	const UJY_RoomData* NextRoomData = RoomFlow->GetNextRoomData();
	if (NextRoomData == nullptr)
		return;

	if (NextRoomData->IsCombatRoom() == true)
	{
		AssignDoorBlessingElements(PlayerController);
		return;
	}

	AssignSingleOpenDoor(NextRoomData->GetRoomType());
}

/* 구슬은 물체의 Active 동작(UJY_ElementLookAction)이 계열을 보고 켠다 */
// [Server]
void UJY_RoomRewardSubsystem::AssignDoorBlessingElements(const AJY_PlayerController& PlayerController)
{
	TArray<FGameplayTag> ElementTags = FindOfferableElementTags(PlayerController);
	Algo::RandomShuffle(ElementTags);

	for (int32 DoorIndex = 0; DoorIndex < ExitDoors.Num() && DoorIndex < ElementTags.Num(); ++DoorIndex)
	{
		AJY_Object* ExitDoor = ExitDoors[DoorIndex].Get();
		if (ExitDoor == nullptr)
			continue;

		/* 계열이 발동과 같은 깨우기에 실려 가서, 클라 모습 Action이 계열을 안다 */
		ExitDoor->SetElementTag(ElementTags[DoorIndex]);
		ExitDoor->RequestActivate(nullptr);
	}
}

/* 무작위 문 하나만 연다 — 나머지는 잠가 방이 열려도 창살이 남는다. 구슬은 UJY_RoomTypeLookAction이 방 종류를 보고 켠다 */
// [Server]
void UJY_RoomRewardSubsystem::AssignSingleOpenDoor(const FGameplayTag& NextRoomType)
{
	const int32 OpenDoorIndex = FMath::RandRange(0, ExitDoors.Num() - 1);
	for (int32 DoorIndex = 0; DoorIndex < ExitDoors.Num(); ++DoorIndex)
	{
		AJY_Object* ExitDoor = ExitDoors[DoorIndex].Get();
		if (ExitDoor == nullptr)
			continue;

		UJY_RoomExitComponent* ExitComponent = ExitDoor->FindComponentByClass<UJY_RoomExitComponent>();
		if (DoorIndex != OpenDoorIndex)
		{
			ExitComponent->SetLocked(true);
			continue;
		}

		ExitComponent->SetNextRoomType(NextRoomType);
		ExitDoor->RequestActivate(nullptr);
	}
}

// [Server]
void UJY_RoomRewardSubsystem::RegisterExitDoor(AJY_Object* ExitDoor)
{
	ExitDoors.AddUnique(ExitDoor);
}

// [Server]
void UJY_RoomRewardSubsystem::UnregisterExitDoor(AJY_Object* ExitDoor)
{
	ExitDoors.Remove(ExitDoor);
}

// [Server]
void UJY_RoomRewardSubsystem::SetNextRewardElement(const FGameplayTag& ElementTag)
{
	NextRewardElementTag = ElementTag;
}

/* 서버가 지우면 클라 복제본도 지워진다 */
// [Server]
void UJY_RoomRewardSubsystem::DestroyRewardObject()
{
	AJY_Object* Object = RewardObject.Get();
	if (Object == nullptr)
		return;

	Object->Destroy();
	RewardObject.Reset();
}
