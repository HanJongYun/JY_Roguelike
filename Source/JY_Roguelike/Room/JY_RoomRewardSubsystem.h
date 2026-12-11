#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "Room/JY_RoomFlowSubsystem.h"
#include "JY_RoomRewardSubsystem.generated.h"

class AJY_Object;
class AJY_PlayerController;

/* 방을 깨면 보상 물체를 놓고, 보상을 받으면 방 흐름에 알려 출구 문을 연다 (서버) */
UCLASS()
class UJY_RoomRewardSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

public:
	/* 방의 출구 문을 문양 받을 문 목록에 넣고 뺀다 */
	void RegisterExitDoor(AJY_Object* ExitDoor);

	void UnregisterExitDoor(AJY_Object* ExitDoor);

	/* 플레이어가 지나간 문의 계열 — 다음 보상 구슬 계열로 쓴다 */
	void SetNextRewardElement(const FGameplayTag& ElementTag);

private:
	/* 방 단계가 바뀜 — 보상 단계면 보상 물체를 놓고, 다른 단계면 남은 보상 물체를 치운다 */
	void HandleRoomPhaseChanged(const ULevel* RoomLevel, EJY_RoomPhase NewPhase);

	/* 플레이어가 카드를 골랐다 — 보상 물체로 연 3택1이면 물체를 치우고 문을 연다 */
	void HandleBlessingChosen(AJY_PlayerController* PlayerController);

	/* 축복 보상 물체를 플레이어 앞에 만든다. 줄 것이 없으면 false */
	bool SpawnBlessingReward();

	/* 이번 보상의 계열 — 낼 카드가 있는 계열 중 무작위. 없으면 빈 태그 */
	FGameplayTag PickRewardElementTag(const AJY_PlayerController& PlayerController) const;

	/* 보상이 놓일 곳 — 플레이어 앞 바닥. 앞이 벽이면 플레이어 발밑 */
	FVector FindRewardLocation(const AJY_PlayerController& PlayerController) const;

	void FinishRoomReward();

	/* 다음 칸 방에 맞게 문 구슬을 켠다 */
	void AssignDoorElements(const AJY_PlayerController& PlayerController);

	/* 등록된 문마다 서로 다른 계열 구슬을 켠다 */
	void AssignDoorBlessingElements(const AJY_PlayerController& PlayerController);

	/* 문 하나만 그 방 종류로 열고 나머지는 잠근다 */
	void AssignSingleOpenDoor(const FGameplayTag& NextRoomType);

	/* 낼 카드가 있는 계열 목록 */
	TArray<FGameplayTag> FindOfferableElementTags(const AJY_PlayerController& PlayerController) const;

	void DestroyRewardObject();

private:
	/* 지금 방에 놓인 보상 물체 — 받았거나 방을 떠나면 없다 */
	TWeakObjectPtr<AJY_Object> RewardObject;

	/* 지금 켜진 방들의 출구 문 */
	TArray<TWeakObjectPtr<AJY_Object>> ExitDoors;

	/* 지나간 문의 계열 — 다음 보상에서 쓰고 비운다 */
	FGameplayTag NextRewardElementTag;

	FTimerHandle FinishRewardTimerHandle;
};
