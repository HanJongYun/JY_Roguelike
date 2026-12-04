#include "AbilitySystem/Abilities/JY_GameplayAbility.h"
#include "AbilitySystem/JY_AbilitySystemComponent.h"
#include "Blessing/JY_BlessingData.h"
#include "Blessing/JY_OwnedBlessingComponent.h"
#include "Combat/JY_CombatQuerySubsystem.h"
#include "Object/JY_Object.h"
#include "System/JY_GameplayTags.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimMontage.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_GameplayAbility)

namespace JY_GameplayAbility
{
	/* 놓을 물체의 바닥 찾기 — 위로 조금, 아래로 넉넉히 (cm) */
	static constexpr float FloorTraceUp = 100.0f;
	static constexpr float FloorTraceDown = 1000.0f;
}

UJY_GameplayAbility::UJY_GameplayAbility(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	/* 어빌리티 안에 상태(태스크·델리게이트 핸들)를 두므로 액터마다 인스턴스 1개 */
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	/* 죽으면 모든 어빌리티 차단 — Status.Death.Dying도 부모 태그 일치로 걸린다(FGameplayTagContainer::HasAny) */
	ActivationBlockedTags.AddTag(JYGameplayTags::Status_Death);
}

UJY_AbilitySystemComponent* UJY_GameplayAbility::GetJYAbilitySystemComponentFromActorInfo() const
{
	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	return CastChecked<UJY_AbilitySystemComponent>(AbilitySystemComponent);
}

// [OwnClient]
/* 바닥 충돌 대신 발 높이 평면 — 커서가 벽·적 위에 있어도 방향이 틀어지지 않는다 */
FVector UJY_GameplayAbility::ComputeCursorDirection() const
{
	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	const FVector ForwardVector = AvatarActor->GetActorForwardVector();
	const FVector ForwardDirection = ForwardVector.GetSafeNormal2D();

	/* 커서가 화면 밖이면 광선을 못 만든다 */
	const APlayerController* PlayerController = CurrentActorInfo->PlayerController.Get();
	FVector RayOrigin;
	FVector RayDirection;
	if (PlayerController->DeprojectMousePositionToWorld(OUT RayOrigin, OUT RayDirection) == false)
		return ForwardDirection;

	const FVector AvatarLocation = AvatarActor->GetActorLocation();
	const float FootHeight = AvatarLocation.Z - AvatarActor->GetSimpleCollisionHalfHeight();
	const FVector FootPoint(AvatarLocation.X, AvatarLocation.Y, FootHeight);
	const FPlane FootPlane(FootPoint, FVector::UpVector);
	const FVector CursorPoint = FMath::RayPlaneIntersection(RayOrigin, RayDirection, FootPlane);
	const FVector ToCursor = CursorPoint - AvatarLocation;
	const FVector CursorDirection = ToCursor.GetSafeNormal2D();

	/* 커서가 발밑이면 방향이 없다 */
	if (CursorDirection.IsNearlyZero() == true)
		return ForwardDirection;

	return CursorDirection;
}

// [Server] [OwnClient]
/* 루트모션 중엔 CMC가 몸을 돌리지 않는다(bAllowPhysicsRotationDuringAnimRootMotion=false, CharacterMovementComponent.cpp:3044) → 동작 시작 때 직접 돌린다 */
void UJY_GameplayAbility::FaceDirection(const FVector& Direction) const
{
	const FRotator DirectionRotation = Direction.Rotation();
	const FRotator YawRotation(0.0f, DirectionRotation.Yaw, 0.0f);
	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	AvatarActor->SetActorRotation(YawRotation);
}

// [Server] [OwnClient]
void UJY_GameplayAbility::ApplyHitInShape(const FJY_HitShape& Shape, const FTransform& Origin, int32 ActionMultiplier, const FGameplayTag& ActionTag, float KnockbackSpeed, float KnockbackForce, float KnockbackLiftForce, FGameplayTag HitCueTag, TSubclassOf<UCameraShakeBase> HitCameraShake, const FVector& ObjectPushDirection) const
{
	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	const UWorld* World = GetWorld();
	const UJY_CombatQuerySubsystem* CombatQuery = World->GetSubsystem<UJY_CombatQuerySubsystem>();
	TArray<FJY_CombatTarget> Targets;
	CombatQuery->FindTargets(Shape, Origin, AvatarActor, OUT Targets);

	const FVector OriginLocation = Origin.GetLocation();
	ApplyHitToTargets(Targets, OriginLocation, ActionMultiplier, ActionTag, KnockbackSpeed, KnockbackForce, KnockbackLiftForce, HitCueTag, HitCameraShake, ObjectPushDirection);
}

// [Server] [OwnClient]
/* 서버 확인을 기다리면 왕복 지연만큼 늦어 조종 클라는 같은 판정을 미리 돌려 화면만 흔든다. 밀기 방향 = 판정 원점 → 대상 */
void UJY_GameplayAbility::ApplyHitToTargets(TConstArrayView<FJY_CombatTarget> Targets, const FVector& OriginLocation, int32 ActionMultiplier, const FGameplayTag& ActionTag, float KnockbackSpeed, float KnockbackForce, float KnockbackLiftForce, FGameplayTag HitCueTag, TSubclassOf<UCameraShakeBase> HitCameraShake, const FVector& ObjectPushDirection) const
{
	if (Targets.Num() == 0)
		return;

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	const UJY_CombatQuerySubsystem* CombatQuery = GetWorld()->GetSubsystem<UJY_CombatQuerySubsystem>();
	const FJY_BlessingEntry* ActionBlessing = FindActionBlessing(ActionTag);

	/* 화면 흔들림과 같은 순간 — 서버 답을 기다리면 늦다 */
	if (CurrentActorInfo->IsLocallyControlled() == true && ActionBlessing != nullptr)
	{
		SpawnBlessingHitEffects(*ActionBlessing, Targets);

		/* 맞힘 이벤트 GA(번개 튕김)는 예측 발동 — 조종 클라가 보내면 같은 자리로 서버에서도 돈다 */
		if (ActionBlessing->HitEventTag.IsValid() == true)
		{
			SendBlessingHitEvent(*ActionBlessing, Targets);
		}
	}

	if (CurrentActorInfo->IsNetAuthority() == true)
	{
		/* 이 행동에 축복이 붙어 있으면 칼 피해가 그 계열 속성이 되고 상태이상을 건다. 없으면 물리 */
		FGameplayTag ElementTag = JYGameplayTags::Element_Physical;
		FGameplayTag StatusTag;
		if (ActionBlessing != nullptr)
		{
			ElementTag = ActionBlessing->ElementTag;
			StatusTag = ActionBlessing->StatusTag;
		}

		for (const FJY_CombatTarget& Target : Targets)
		{
			const FVector ToTarget = Target.Location - OriginLocation;
			const FVector KnockbackDirection = ToTarget.GetSafeNormal2D();

			FJY_HitPayload HitPayload;
			HitPayload.DamageType = EJY_DamageType::Strike;
			HitPayload.ActionMultiplier = ActionMultiplier;
			HitPayload.ActionTag = ActionTag;
			HitPayload.ElementTag = ElementTag;
			HitPayload.StatusTag = StatusTag;
			HitPayload.KnockbackImpulse = FVector2f(KnockbackDirection.X, KnockbackDirection.Y) * KnockbackSpeed;
			HitPayload.KnockbackForce = KnockbackDirection * KnockbackForce + FVector::UpVector * KnockbackLiftForce;
			HitPayload.HitCueTag = HitCueTag;
			HitPayload.Instigator = AvatarActor;
			HitPayload.ObjectPushDirection = ObjectPushDirection;
			CombatQuery->ApplyHit(Target, HitPayload);

			/* 축복이 맞은 적마다 더 놓는 물체 (불꽃 발도 폭발) */
			if (ActionBlessing != nullptr)
			{
				PlaceObjects(ActionBlessing->TargetSpawnActors, ActionBlessing, Target.Location);
			}
		}
	}

	if (CurrentActorInfo->IsLocallyControlled() == true && HitCameraShake != nullptr)
	{
		const APlayerController* PlayerController = CurrentActorInfo->PlayerController.Get();
		APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager;
		CameraManager->StartCameraShake(HitCameraShake);
	}
}

// [Server] [OwnClient]
/* 표 데이터는 양쪽에 있고 가진 목록은 조종 클라에 복제된다 */
const FJY_BlessingEntry* UJY_GameplayAbility::FindActionBlessing(const FGameplayTag& ActionTag) const
{
	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	const UJY_OwnedBlessingComponent* OwnedBlessingComponent = AvatarActor->FindComponentByClass<UJY_OwnedBlessingComponent>();
	return OwnedBlessingComponent->FindActionBlessing(ActionTag);
}

// [OwnClient]
void UJY_GameplayAbility::SpawnBlessingHitEffects(const FJY_BlessingEntry& ActionBlessing, TConstArrayView<FJY_CombatTarget> Targets) const
{
	if (ActionBlessing.HitEffect == nullptr)
		return;

	UWorld* World = GetWorld();
	for (const FJY_CombatTarget& Target : Targets)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, ActionBlessing.HitEffect, Target.Location);
	}
}

// [OwnClient]
/* Mass 적은 액터가 없어 위치로 넘긴다 — 받는 GA가 그 자리 주변 적을 다시 찾는다. 이벤트로 발동한 예측 GA는 이벤트 값을 서버로 보낸다 (AbilitySystemComponent_Abilities.cpp:1937) */
void UJY_GameplayAbility::SendBlessingHitEvent(const FJY_BlessingEntry& ActionBlessing, TConstArrayView<FJY_CombatTarget> Targets) const
{
	FGameplayAbilityTargetDataHandle TargetDataHandle;
	for (const FJY_CombatTarget& Target : Targets)
	{
		FGameplayAbilityTargetData_LocationInfo* LocationData = new FGameplayAbilityTargetData_LocationInfo();
		LocationData->TargetLocation.LocationType = EGameplayAbilityTargetingLocationType::LiteralTransform;
		LocationData->TargetLocation.LiteralTransform = FTransform(Target.Location);
		TargetDataHandle.Add(LocationData);
	}

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	FGameplayEventData EventData;
	EventData.Instigator = AvatarActor;
	EventData.TargetData = TargetDataHandle;
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(AvatarActor, ActionBlessing.HitEventTag, EventData);
}

// [Server]
/* 화살비 지점·내려찍기 착지 공용 */
void UJY_GameplayAbility::SpawnHitActors(const TArray<TSubclassOf<AJY_Object>>& ActorClasses, const FGameplayTag& ActionTag, const FVector& Location) const
{
	if (CurrentActorInfo->IsNetAuthority() == false)
		return;

	/* 스킬 줄 = 축복 없는 기본, 축복 줄 = 그 축복이 더하는 것 — 축복 전용 물체가 기본 스킬에 나오지 않게 */
	const FJY_BlessingEntry* ActionBlessing = FindActionBlessing(ActionTag);
	PlaceObjects(ActorClasses, ActionBlessing, Location);
	if (ActionBlessing != nullptr)
	{
		PlaceObjects(ActionBlessing->HitSpawnActors, ActionBlessing, Location);
	}
}

// [Server]
/* 판정 원점은 몸 높이라 아래로 바닥을 찾아 놓는다. 속성별 모습·상태이상은 물체의 Action이 정한다 — 스킬은 무엇을 놓을지만 안다 */
void UJY_GameplayAbility::PlaceObjects(TConstArrayView<TSubclassOf<AJY_Object>> ActorClasses, const FJY_BlessingEntry* ActionBlessing, const FVector& Location) const
{
	if (ActorClasses.IsEmpty() == true)
		return;

	FGameplayTag ElementTag;
	FGameplayTag StatusTag;
	if (ActionBlessing != nullptr)
	{
		ElementTag = ActionBlessing->ElementTag;
		StatusTag = ActionBlessing->StatusTag;
	}

	UWorld* World = GetWorld();
	const FVector TraceStart = Location + FVector(0.0f, 0.0f, JY_GameplayAbility::FloorTraceUp);
	const FVector TraceEnd = Location - FVector(0.0f, 0.0f, JY_GameplayAbility::FloorTraceDown);
	FHitResult FloorHit;
	const bool bFloorFound = World->LineTraceSingleByObjectType(OUT FloorHit, TraceStart, TraceEnd, FCollisionObjectQueryParams(ECC_WorldStatic));
	const FVector FloorLocation = bFloorFound == true ? FloorHit.ImpactPoint : Location;

	APawn* AvatarPawn = Cast<APawn>(GetAvatarActorFromActorInfo());
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = AvatarPawn;
	SpawnParameters.Instigator = AvatarPawn;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FRotator YawRotation(0.0f, AvatarPawn->GetActorRotation().Yaw, 0.0f);
	for (const TSubclassOf<AJY_Object>& ActorClass : ActorClasses)
	{
		if (ActorClass == nullptr)
			continue;

		AJY_Object* PlacedObject = World->SpawnActor<AJY_Object>(ActorClass, FloorLocation, YawRotation, SpawnParameters);
		PlacedObject->SetSourceBlessing(ElementTag, StatusTag);
		PlacedObject->RequestActivate(AvatarPawn);
	}
}

// [Server] [OwnClient]
/* 몽타주가 끝나면 어빌리티도 끝내고, 어빌리티가 끝나면 몽타주도 블렌드 아웃 (bStopWhenAbilityEnds) */
void UJY_GameplayAbility::PlayMontageUntilEnd(UAnimMontage* MontageToPlay, float MontagePlayRate, FName StartSection, float RootMotionScale)
{
	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, MontageToPlay, MontagePlayRate, StartSection, true, RootMotionScale);
	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnMontageEnded);
	MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::OnMontageEnded);
	MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnMontageCancelled);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnMontageCancelled);
	MontageTask->ReadyForActivation();
}

void UJY_GameplayAbility::OnMontageEnded()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UJY_GameplayAbility::OnMontageCancelled()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}
