#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "Room/JY_RoomFlowSubsystem.h"
#include "JY_RoomRewardSubsystem.generated.h"

class AJY_Object;
class AJY_PlayerController;
class ULevel;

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

private:
	/* 방 단계가 바뀜 — 보상 단계면 보상 물체를 놓고, 다른 단계면 남은 보상 물체를 치운다 */
	void HandleRoomPhaseChanged(const ULevel* RoomLevel, EJY_RoomPhase NewPhase);

	/* 플레이어가 카드를 골랐다 — 보상 물체로 연 3택1이면 물체를 치우고 문을 연다 */
	void HandleBlessingChosen(AJY_PlayerController* PlayerController);

	/* 이 방의 축복 보상 물체를 보상 지점에 만든다. 줄 것이 없으면 false */
	bool SpawnBlessingReward(const ULevel& RoomLevel);

	/* 이번 보상의 계열 — 낼 카드가 있는 계열 중 무작위. 없으면 빈 태그 */
	FGameplayTag PickRewardElementTag(const AJY_PlayerController& PlayerController) const;

	/* 방의 보상 지점 (AJY_RoomRewardPoint). 없으면 방 시작 지점 */
	FTransform FindRewardTransform(const ULevel& RoomLevel) const;

	void FinishRoomReward();

	void DestroyRewardObject();

private:
	/* 지금 방에 놓인 보상 물체 — 받았거나 방을 떠나면 없다 */
	TWeakObjectPtr<AJY_Object> RewardObject;

	FTimerHandle FinishRewardTimerHandle;
};
