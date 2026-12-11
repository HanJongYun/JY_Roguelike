#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "JY_RoomFlowSubsystem.generated.h"

class UJY_RegionData;
class UJY_RoomData;
class ULevel;
class ACharacter;
class APlayerController;
class APlayerStart;

/* 방의 단계 — 차례: Locked → Reward → Open. 전투 방이 아니면 들어가자마자 Open */
enum class EJY_RoomPhase : uint8
{
	/* 싸우는 중 — 출구 문이 잠겨 있다 */
	Locked,

	/* 방을 깸 — 보상을 받기 전이라 출구 문은 아직 잠겨 있다 */
	Reward,

	/* 출구 문이 열림 */
	Open
};

/* 지금 방의 단계가 바뀜 — 새 방에 들어올 때도 온다 (서버) */
DECLARE_MULTICAST_DELEGATE_TwoParams(FJY_OnRoomPhaseChanged, const ULevel* /*RoomLevel*/, EJY_RoomPhase /*NewPhase*/);

/* 새 방에 들어옴 — 방 레벨과 그 방의 정보 (서버) */
DECLARE_MULTICAST_DELEGATE_TwoParams(FJY_OnRoomEntered, const ULevel* /*RoomLevel*/, const UJY_RoomData* /*RoomData*/);

/* 던전 지역 맵에서 방을 차례로 켜고 플레이어를 옮긴다 (서버) */
UCLASS()
class UJY_RoomFlowSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

public:
	/* 던전 지역 맵인가 (맵 World Settings에 RegionData가 있음) */
	bool IsRegionMap() const;

	/* 플레이어 캐릭터를 만들어도 되나 — 지역 맵이면 첫 방에 들어간 뒤부터, 아니면 항상 */
	bool CanStartPlayer() const;

	/* 지금 방 레벨 (지역 맵이 아니거나 첫 방 전이면 nullptr) */
	const ULevel* GetCurrentRoomLevel() const;

	/* 다음 칸 방 데이터 (마지막 칸이거나 첫 방 전이면 nullptr) */
	const UJY_RoomData* GetNextRoomData() const;

	/* 지금 방의 PlayerStart (첫 방 전이면 nullptr) */
	APlayerStart* GetCurrentRoomPlayerStart() const;

	/* 지금 방의 PlayerStart 위치 */
	FVector GetCurrentRoomStartLocation() const;

	/* 시작 지점 바로 아래 바닥에 캐릭터가 딱 서는 위치 (바닥이 없으면 그대로) */
	FVector FindStandLocation(const ACharacter* Character, const FVector& StartLocation) const;

	/* 출구 문을 지났다 — 문이 열린 뒤면 다음 칸 방을 켜고 옮김. 마지막 칸이면 로비로. 받아들였으면 true */
	bool RequestNextRoom();

	/* 지금 방을 깸 — 보상 단계로 */
	void ClearCurrentRoom();

	/* 지금 방의 보상이 끝남 (받았거나 줄 것이 없음) — 출구 문이 열린다 */
	void FinishRoomReward();

	/* 이 방 레벨이 지금 방이고 출구 문이 열린 단계인가 */
	bool IsRoomOpen(const ULevel* RoomLevel) const;

	/* 지금 방의 단계가 바뀜 */
	FJY_OnRoomPhaseChanged OnRoomPhaseChanged;

	/* 새 방에 들어옴 — 웨이브가 듣고 적을 낸다 */
	FJY_OnRoomEntered OnRoomEntered;

private:
	/* 정해 둔 이 칸의 방을 켜기 시작 — 다 켜지면 TryEnterNextRoom */
	void LoadRoom(int32 SlotIndex);

	/* 이번 런의 방 순서를 정한다 — 칸 종류마다 그 종류의 안 나온 방 하나 */
	void PlanRooms();

	/* 방에 들어옴 — 전투 방이 아니면(상점) 바로 문이 열린 단계 */
	void EnterRoom(const ULevel* RoomLevel, const UJY_RoomData& RoomData);

	void SetRoomPhase(EJY_RoomPhase NewPhase);

	/* 다음 방 레벨이 서버에 다 올라옴 (LoadStreamLevel 완료 콜백) */
	UFUNCTION()
	void HandleNextRoomLoaded();

	/* 플레이어 클라가 새 방을 띄웠고 화면이 다 어두워졌으면 옮기고, 아니면 잠시 뒤 다시 확인 */
	void TryEnterNextRoom();

	/* 플레이어는 항상 한 명 — 아직 접속 전이면 nullptr */
	APlayerController* GetPlayerController() const;

	bool HasPlayerInitializedLevel(const ULevel* Level) const;

	/* 플레이어 캐릭터를 방 PlayerStart로 */
	void MovePlayerToStart(const ULevel* Level) const;

	/* 첫 방에 들어오기를 기다리던 플레이어 캐릭터를 만든다 */
	void StartWaitingPlayer() const;

	/* 플레이어 화면을 검게 덮거나(true) 걷음(false) */
	void FadePlayerScreen(bool bFadeOut) const;

	/* 마지막 칸을 지나면 로비로 */
	void ReturnToHub() const;

private:
	UPROPERTY()
	TObjectPtr<const UJY_RegionData> RegionData;

	/* 지금 방이 몇 번째 칸인지 */
	int32 CurrentSlotIndex = INDEX_NONE;

	TSoftObjectPtr<UWorld> CurrentRoom;

	EJY_RoomPhase CurrentRoomPhase = EJY_RoomPhase::Locked;

	/* 이번 런의 방 순서 — 칸 번호마다 하나 (PlanRooms) */
	UPROPERTY()
	TArray<TObjectPtr<const UJY_RoomData>> PlannedRooms;

	/* 켜는 중인 다음 방 */
	TSoftObjectPtr<UWorld> PendingRoom;

	/* 켜는 중인 방의 칸 번호 */
	int32 PendingSlotIndex = INDEX_NONE;

	/* 화면이 다 어두워지는 시각 (월드 시간) */
	double FadeOutEndSeconds = 0.0;

	FTimerHandle EnterRetryTimerHandle;

	/* LoadStreamLevel 완료 콜백 구분 번호 */
	int32 NextLatentUUID = 0;
};
