#include "Room/JY_RoomRewardSubsystem.h"
#include "Blessing/JY_BlessingChoiceSubsystem.h"
#include "Blessing/JY_BlessingData.h"
#include "Object/JY_Object.h"
#include "Player/JY_PlayerController.h"
#include "Room/JY_RoomMarker.h"
#include "System/JY_AssetManager.h"
#include "System/JY_GameData.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "TimerManager.h"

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

	if (SpawnBlessingReward(*RoomLevel) == true)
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
bool UJY_RoomRewardSubsystem::SpawnBlessingReward(const ULevel& RoomLevel)
{
	UWorld* World = GetWorld();
	const AJY_PlayerController* PlayerController = Cast<AJY_PlayerController>(World->GetFirstPlayerController());
	if (PlayerController == nullptr)
		return false;

	const FGameplayTag ElementTag = PickRewardElementTag(*PlayerController);
	if (ElementTag.IsValid() == false)
		return false;

	const UJY_GameData* GameData = UJY_AssetManager::Get().GetGameData();
	if (ensureMsgf(GameData->BlessingRewardObjectClass != nullptr, TEXT("DA_JY_GameData에 BlessingRewardObjectClass가 없음")) == false)
		return false;

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FTransform RewardTransform = FindRewardTransform(RoomLevel);
	AJY_Object* SpawnedObject = World->SpawnActor<AJY_Object>(GameData->BlessingRewardObjectClass, RewardTransform, SpawnParameters);

	/* 만든 프레임 안에 정하면 첫 복제에 함께 실려, 클라는 모습 Action을 실행할 때 이미 계열을 안다 */
	SpawnedObject->SetElementTag(ElementTag);
	RewardObject = SpawnedObject;
	return true;
}

/* 계열 목록은 축복 표에 있는 것 그대로 — 계열이 늘면 표에 줄만 더한다 */
// [Server]
FGameplayTag UJY_RoomRewardSubsystem::PickRewardElementTag(const AJY_PlayerController& PlayerController) const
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

	if (ElementTags.IsEmpty() == true)
		return FGameplayTag();

	const int32 PickIndex = FMath::RandRange(0, ElementTags.Num() - 1);
	return ElementTags[PickIndex];
}

// [Server]
FTransform UJY_RoomRewardSubsystem::FindRewardTransform(const ULevel& RoomLevel) const
{
	for (const AActor* Actor : RoomLevel.Actors)
	{
		const AJY_RoomRewardPoint* RewardPoint = Cast<AJY_RoomRewardPoint>(Actor);
		if (RewardPoint != nullptr)
			return FTransform(RewardPoint->GetActorRotation(), RewardPoint->GetActorLocation());
	}

	/* 보상 지점을 안 놓은 방 — 배치 실수라 드러내고, 받을 수는 있게 시작 지점에 놓는다 */
	const UObject* LevelOuter = RoomLevel.GetOuter();
	ensureMsgf(false, TEXT("%s에 AJY_RoomRewardPoint가 없음"), *LevelOuter->GetName());

	const UJY_RoomFlowSubsystem* RoomFlow = GetWorld()->GetSubsystem<UJY_RoomFlowSubsystem>();
	return FTransform(RoomFlow->GetCurrentRoomStartLocation());
}

// [Server]
void UJY_RoomRewardSubsystem::FinishRoomReward()
{
	UJY_RoomFlowSubsystem* RoomFlow = GetWorld()->GetSubsystem<UJY_RoomFlowSubsystem>();
	RoomFlow->FinishRoomReward();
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
