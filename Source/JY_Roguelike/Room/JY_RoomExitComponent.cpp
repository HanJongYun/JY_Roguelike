#include "Room/JY_RoomExitComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "Object/JY_Object.h"
#include "Room/JY_RoomRewardSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_RoomExitComponent)

namespace JY_RoomExit
{
	static const FName BarrierTag(TEXT("Barrier"));
	static const FName GateTag(TEXT("Gate"));
	static const FName OpenLightTag(TEXT("OpenLight"));
}

/* 열림 상태만 복제 — 물체가 처음부터 휴면이라 바꿀 때만 FlushNetDormancy */
UJY_RoomExitComponent::UJY_RoomExitComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	SetCanEverAffectNavigation(false);
}

void UJY_RoomExitComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const //override
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UJY_RoomExitComponent, bOpen);
	DOREPLIFETIME(UJY_RoomExitComponent, NextRoomType);
}

template <typename T>
T* UJY_RoomExitComponent::FindPart(FName PartTag) const
{
	TArray<UActorComponent*> Parts = GetOwner()->GetComponentsByTag(T::StaticClass(), PartTag);
	ensureMsgf(Parts.Num() > 0, TEXT("%s: 태그 %s인 부품이 없음"), *GetOwner()->GetName(), *PartTag.ToString());
	return Parts.Num() > 0 ? Cast<T>(Parts[0]) : nullptr;
}

/* 방 흐름은 문 BeginPlay 뒤에 방에 들어온다 — 알림을 먼저 구독하고, 이미 깬 방이면 바로 연다 */
// [Server] [Client]
void UJY_RoomExitComponent::BeginPlay() //override
{
	Super::BeginPlay();

	ApplyOpenState();

	if (GetOwner()->HasAuthority() == false)
		return;

	OnComponentBeginOverlap.AddDynamic(this, &ThisClass::HandlePassBeginOverlap);

	/* 문양은 보상이 끝날 때 보상 쪽이 나눠 준다 — 방이 켜질 때 문을 알려 둔다 */
	AJY_Object* ExitDoor = Cast<AJY_Object>(GetOwner());
	UJY_RoomRewardSubsystem* RoomReward = GetWorld()->GetSubsystem<UJY_RoomRewardSubsystem>();
	if (ExitDoor != nullptr && RoomReward != nullptr)
	{
		RoomReward->RegisterExitDoor(ExitDoor);
	}

	UJY_RoomFlowSubsystem* RoomFlow = GetWorld()->GetSubsystem<UJY_RoomFlowSubsystem>();
	if (RoomFlow == nullptr)
		return;

	RoomPhaseChangedHandle = RoomFlow->OnRoomPhaseChanged.AddUObject(this, &ThisClass::HandleRoomPhaseChanged);
	SetOpen(RoomFlow->IsRoomOpen(GetOwner()->GetLevel()));
}

// [Server] [Client]
void UJY_RoomExitComponent::EndPlay(const EEndPlayReason::Type EndPlayReason) //override
{
	UJY_RoomFlowSubsystem* RoomFlow = GetWorld()->GetSubsystem<UJY_RoomFlowSubsystem>();
	if (RoomFlow != nullptr)
	{
		RoomFlow->OnRoomPhaseChanged.Remove(RoomPhaseChangedHandle);
	}

	AJY_Object* ExitDoor = Cast<AJY_Object>(GetOwner());
	UJY_RoomRewardSubsystem* RoomReward = GetWorld()->GetSubsystem<UJY_RoomRewardSubsystem>();
	if (GetOwner()->HasAuthority() == true && ExitDoor != nullptr && RoomReward != nullptr)
	{
		RoomReward->UnregisterExitDoor(ExitDoor);
	}

	Super::EndPlay(EndPlayReason);
}

// [Server]
void UJY_RoomExitComponent::HandleRoomPhaseChanged(const ULevel* RoomLevel, EJY_RoomPhase NewPhase)
{
	if (RoomLevel != GetOwner()->GetLevel())
		return;

	SetOpen(NewPhase == EJY_RoomPhase::Open && bLocked == false);
}

// [Server]
void UJY_RoomExitComponent::SetNextRoomType(const FGameplayTag& InNextRoomType)
{
	/* 휴면 액터는 깨워야 바뀐 값이 나간다 */
	GetOwner()->FlushNetDormancy();
	NextRoomType = InNextRoomType;
}

// [Server]
void UJY_RoomExitComponent::SetLocked(bool bNewLocked)
{
	bLocked = bNewLocked;
}

// [Server]
void UJY_RoomExitComponent::SetOpen(bool bNewOpen)
{
	if (bOpen == bNewOpen)
		return;

	/* 휴면 액터는 깨워야 바뀐 값이 나간다 */
	GetOwner()->FlushNetDormancy();
	bOpen = bNewOpen;

	/* 서버는 OnRep이 안 불리므로 직접 */
	ApplyOpenState();
}

// [Server]
void UJY_RoomExitComponent::HandlePassBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	/* 적·소환물이 문에 닿아도 넘어가지 않게 */
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (Pawn == nullptr || Pawn->IsPlayerControlled() == false)
		return;

	/* 문에 몇 프레임 겹쳐 불려도 받아들여진 첫 번째만 계열을 넘긴다 */
	UJY_RoomFlowSubsystem* RoomFlow = GetWorld()->GetSubsystem<UJY_RoomFlowSubsystem>();
	if (RoomFlow->RequestNextRoom() == false)
		return;

	const AJY_Object* ExitDoor = Cast<AJY_Object>(GetOwner());
	UJY_RoomRewardSubsystem* RoomReward = GetWorld()->GetSubsystem<UJY_RoomRewardSubsystem>();
	if (ExitDoor != nullptr && RoomReward != nullptr)
	{
		RoomReward->SetNextRewardElement(ExitDoor->GetElementTag());
	}
}

/* 클라도 벽을 켜고 꺼야 이동 예측이 서버와 맞는다 */
// [Client]
void UJY_RoomExitComponent::OnRep_Open()
{
	ApplyOpenState();
}

/*
 * 통과 감지는 열렸을 때만 켠다 — 켜는 순간 겹침을 다시 계산해 문에 붙어 있던 캐릭터도 잡힌다 (PrimitiveComponentPhysics.cpp:1385).
 * 계속 켜 두면 잠겼을 때 무시한 "들어옴"이 다시 오지 않는다
 */
// [Server] [Client]
void UJY_RoomExitComponent::ApplyOpenState()
{
	SetCollisionEnabled(bOpen == true ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);

	if (UPrimitiveComponent* Barrier = FindPart<UPrimitiveComponent>(JY_RoomExit::BarrierTag))
	{
		Barrier->SetCollisionEnabled(bOpen == true ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}

	if (USceneComponent* Gate = FindPart<USceneComponent>(JY_RoomExit::GateTag))
	{
		Gate->SetVisibility(bOpen == false);
	}

	if (USceneComponent* OpenLight = FindPart<USceneComponent>(JY_RoomExit::OpenLightTag))
	{
		OpenLight->SetVisibility(bOpen == true);
	}
}
