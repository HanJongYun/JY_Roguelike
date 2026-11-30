#include "Object/JY_OverlapActivatorComponent.h"
#include "Object/JY_Object.h"
#include "Combat/JY_CombatTypes.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Pawn.h"
#include "Mass/Core/JY_MassEnemySubsystem.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_OverlapActivatorComponent)

/*
 * 주의: 스트리밍으로 들어온 방은 시작 시 겹침 이벤트가 없다 (PrimitiveComponent.cpp:4131).
 * 시작 때 위에 선 폰은 다음 겹침부터 감지
 */
UJY_OverlapActivatorComponent::UJY_OverlapActivatorComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

// [Server] [Client]
void UJY_OverlapActivatorComponent::BeginPlay() //override
{
	Super::BeginPlay();

	AJY_Object* Object = GetOwner<AJY_Object>();
	if (Object == nullptr || Object->HasAuthority() == false)
		return;

	Object->OnActorBeginOverlap.AddDynamic(this, &ThisClass::HandleOwnerBeginOverlap);
	Object->OnStateChanged.AddUObject(this, &ThisClass::HandleStateChanged);

	/* Tick 대신 타이머 — 꺼져 있는(Idle) 동안만 돌린다 */
	GetWorld()->GetTimerManager().SetTimer(MassCheckTimerHandle, this, &ThisClass::CheckMassEnemiesOnTrigger, MassCheckIntervalSeconds, true);
}

// [Server]
void UJY_OverlapActivatorComponent::HandleOwnerBeginOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	if (Cast<APawn>(OtherActor) == nullptr)
		return;

	GetOwner<AJY_Object>()->RequestActivate(OtherActor);
}

// [Server]
void UJY_OverlapActivatorComponent::HandleStateChanged(EJY_ObjectState NewState)
{
	FTimerManager& TimerManager = GetWorld()->GetTimerManager();
	if (NewState != EJY_ObjectState::Idle)
	{
		TimerManager.ClearTimer(MassCheckTimerHandle);
		return;
	}

	TimerManager.SetTimer(MassCheckTimerHandle, this, &ThisClass::CheckMassEnemiesOnTrigger, MassCheckIntervalSeconds, true);

	AJY_Object* Object = GetOwner<AJY_Object>();
	TArray<AActor*> OverlappingPawns;
	Object->GetOverlappingActors(OUT OverlappingPawns, APawn::StaticClass());
	if (OverlappingPawns.Num() == 0)
		return;

	Object->RequestActivate(OverlappingPawns[0]);
}

/*
 * 감지 충돌체(폰과 겹침으로 반응하는 부품)의 월드 상자 위에 Mass 적이 있는지 — 공격과 같은 위치 격자 판정이라 근처 칸의 적만 본다.
 * 월드 축 상자라 돌려 놓은 판은 실제보다 조금 넓게 잡힌다
 */
// [Server]
void UJY_OverlapActivatorComponent::CheckMassEnemiesOnTrigger()
{
	AJY_Object* Object = GetOwner<AJY_Object>();
	const UJY_MassEnemySubsystem* MassEnemySubsystem = GetWorld()->GetSubsystem<UJY_MassEnemySubsystem>();
	if (MassEnemySubsystem == nullptr)
		return;

	TArray<UPrimitiveComponent*> Parts;
	Object->GetComponents(OUT Parts);
	for (const UPrimitiveComponent* Part : Parts)
	{
		if (Part->GetGenerateOverlapEvents() == false || Part->GetCollisionResponseToChannel(ECC_Pawn) != ECR_Overlap)
			continue;

		/* 판정 상자는 중심에서 앞(X)으로 뻗으므로 뒤 끝을 기준점으로 */
		const FBox TriggerBox = Part->Bounds.GetBox();
		const FVector TriggerExtent = TriggerBox.GetExtent();
		FJY_HitShape TriggerShape;
		TriggerShape.Type = EJY_HitShapeType::Box;
		TriggerShape.Length = TriggerExtent.X * 2.0f;
		TriggerShape.Width = TriggerExtent.Y * 2.0f;
		TriggerShape.HalfHeight = TriggerExtent.Z;
		const FVector ShapeStart = TriggerBox.GetCenter() - FVector(TriggerExtent.X, 0.0f, 0.0f);

		TArray<FJY_CombatTarget> Enemies;
		MassEnemySubsystem->FindEnemiesInShape(TriggerShape, ShapeStart, FVector::ForwardVector, OUT Enemies);
		if (Enemies.Num() > 0)
		{
			Object->RequestActivate(nullptr);
			return;
		}
	}
}
