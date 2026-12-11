#include "AbilitySystem/Abilities/JY_GameplayAbility_Attack.h"
#include "AbilitySystem/JY_AbilitySystemComponent.h"
#include "AbilitySystem/Tasks/JY_AbilityTask_WaitDirection.h"
#include "Blessing/JY_BlessingData.h"
#include "Blessing/JY_OwnedBlessingComponent.h"
#include "Combat/JY_CombatQuerySubsystem.h"
#include "Object/JY_Object.h"
#include "System/JY_GameplayTags.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_GameplayAbility_Attack)

namespace JY_GameplayAbility_Attack
{
	/* 놓을 물체의 바닥 찾기 — 위로 조금, 아래로 넉넉히 (cm) */
	static constexpr float FloorTraceUp = 100.0f;
	static constexpr float FloorTraceDown = 1000.0f;
}

UJY_GameplayAbility_Attack::UJY_GameplayAbility_Attack(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ActivationBlockedTags.AddTag(JYGameplayTags::State_Dashing);
}

// [Server] [OwnClient]
/* 서버도 같은 검사를 하므로 서버 몽타주가 발동 RPC 지연만큼 늦게 시작해도 클라와 같은 위치에서 판정한다 */
bool UJY_GameplayAbility_Attack::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const //override
{
	if (Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags) == false)
		return false;

	return IsBlockingAttackActive(ActorInfo) == false;
}

bool UJY_GameplayAbility_Attack::IsBlockingOtherAttacks() const
{
	return false;
}

// [Server] [OwnClient]
/* 막기 태그(BlockAbilitiesWithTag)는 실행 내내 고정이라 "끊기 구간 안에서만 허용"을 표현할 수 없다 → 실행 중 공격에 직접 묻는다 */
bool UJY_GameplayAbility_Attack::IsBlockingAttackActive(const FGameplayAbilityActorInfo* ActorInfo)
{
	const UAbilitySystemComponent* AbilitySystemComponent = ActorInfo->AbilitySystemComponent.Get();
	for (const FGameplayAbilitySpec& AbilitySpec : AbilitySystemComponent->GetActivatableAbilities())
	{
		if (AbilitySpec.IsActive() == false)
			continue;

		const UJY_GameplayAbility_Attack* ActiveAttack = Cast<UJY_GameplayAbility_Attack>(AbilitySpec.GetPrimaryInstance());
		if (ActiveAttack == nullptr)
			continue;

		if (ActiveAttack->IsBlockingOtherAttacks() == true)
			return true;
	}
	return false;
}

// [OwnClient]
/* 공중 여부는 클라가 정해 보낸다 — 서버가 자기 낙하 상태로 정하면 지연만큼 어긋난다 */
FGameplayTag UJY_GameplayAbility_Attack::MakeStartTag() const
{
	const ACharacter* Character = CastChecked<ACharacter>(GetAvatarActorFromActorInfo());
	const UCharacterMovementComponent* MovementComponent = Character->GetCharacterMovement();
	if (MovementComponent->IsFalling() == true)
		return JYGameplayTags::Ability_Start_Air;

	return FGameplayTag();
}

// [OwnClient]
/* 발동 예측 키로 보내야 서버가 같은 실행의 방향으로 받는다 */
void UJY_GameplayAbility_Attack::SendStartDirection(UJY_AbilityTask_WaitDirection* DirectionTask, const FGameplayAbilityActivationInfo& ActivationInfo) const
{
	UJY_AbilitySystemComponent* JYASC = GetJYAbilitySystemComponentFromActorInfo();
	const FPredictionKey ActivationPredictionKey = ActivationInfo.GetActivationPredictionKey();
	FScopedPredictionWindow ScopedPrediction(JYASC, ActivationPredictionKey);

	const FVector Direction = ComputeCursorDirection();
	const FGameplayTag StartTag = MakeStartTag();
	DirectionTask->SendDirection(Direction, StartTag);
}

FTransform UJY_GameplayAbility_Attack::GetAvatarHitOrigin() const
{
	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	const FRotator AvatarRotation = AvatarActor->GetActorRotation();
	const FRotator YawRotation(0.0f, AvatarRotation.Yaw, 0.0f);
	const FVector AvatarLocation = AvatarActor->GetActorLocation();
	return FTransform(YawRotation, AvatarLocation);
}

// [Server] [OwnClient]
void UJY_GameplayAbility_Attack::ApplyHitInShape(const FJY_HitShape& Shape, const FTransform& Origin, int32 ActionMultiplier, const FGameplayTag& ActionTag, float KnockbackSpeed, float KnockbackForce, float KnockbackLiftForce, float StatusGaugeScale, FGameplayTag HitCueTag, TSubclassOf<UCameraShakeBase> HitCameraShake, const FVector& ObjectPushDirection) const
{
	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	const UWorld* World = GetWorld();
	const UJY_CombatQuerySubsystem* CombatQuery = World->GetSubsystem<UJY_CombatQuerySubsystem>();
	TArray<FJY_CombatTarget> Targets;
	CombatQuery->FindTargets(Shape, Origin, AvatarActor, OUT Targets);

	const FVector OriginLocation = Origin.GetLocation();
	ApplyHitToTargets(Targets, OriginLocation, ActionMultiplier, ActionTag, KnockbackSpeed, KnockbackForce, KnockbackLiftForce, StatusGaugeScale, HitCueTag, HitCameraShake, ObjectPushDirection);
}

// [Server] [OwnClient]
/* 서버 확인을 기다리면 왕복 지연만큼 늦어 조종 클라는 같은 판정을 미리 돌려 화면만 흔든다. 밀기 방향 = 판정 원점 → 대상 */
void UJY_GameplayAbility_Attack::ApplyHitToTargets(TConstArrayView<FJY_CombatTarget> Targets, const FVector& OriginLocation, int32 ActionMultiplier, const FGameplayTag& ActionTag, float KnockbackSpeed, float KnockbackForce, float KnockbackLiftForce, float StatusGaugeScale, FGameplayTag HitCueTag, TSubclassOf<UCameraShakeBase> HitCameraShake, const FVector& ObjectPushDirection) const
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
			HitPayload.StatusGaugeScale = StatusGaugeScale;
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
const FJY_BlessingEntry* UJY_GameplayAbility_Attack::FindActionBlessing(const FGameplayTag& ActionTag) const
{
	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	const UJY_OwnedBlessingComponent* OwnedBlessingComponent = AvatarActor->FindComponentByClass<UJY_OwnedBlessingComponent>();
	return OwnedBlessingComponent->FindActionBlessing(ActionTag);
}

// [OwnClient]
void UJY_GameplayAbility_Attack::SpawnBlessingHitEffects(const FJY_BlessingEntry& ActionBlessing, TConstArrayView<FJY_CombatTarget> Targets) const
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
void UJY_GameplayAbility_Attack::SendBlessingHitEvent(const FJY_BlessingEntry& ActionBlessing, TConstArrayView<FJY_CombatTarget> Targets) const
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
void UJY_GameplayAbility_Attack::SpawnHitActors(const TArray<TSubclassOf<AJY_Object>>& ActorClasses, const FGameplayTag& ActionTag, const FVector& Location) const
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
void UJY_GameplayAbility_Attack::PlaceObjects(TConstArrayView<TSubclassOf<AJY_Object>> ActorClasses, const FJY_BlessingEntry* ActionBlessing, const FVector& Location) const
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
	const FVector TraceStart = Location + FVector(0.0f, 0.0f, JY_GameplayAbility_Attack::FloorTraceUp);
	const FVector TraceEnd = Location - FVector(0.0f, 0.0f, JY_GameplayAbility_Attack::FloorTraceDown);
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
