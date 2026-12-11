#include "AbilitySystem/Abilities/JY_GameplayAbility_ArrowRain.h"
#include "AbilitySystem/JY_AbilitySystemComponent.h"
#include "AbilitySystem/Targeting/JY_CursorTargetActor.h"
#include "Blessing/JY_BlessingData.h"
#include "Skill/JY_SkillData.h"
#include "System/JY_GameplayTags.h"
#include "Abilities/Tasks/AbilityTask_WaitTargetData.h"
#include "Animation/AnimInstance.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_GameplayAbility_ArrowRain)

namespace JY_ArrowRain
{
	/* 떨어지는 화살 위치 갱신 간격 (초) — 60번/초 */
	static constexpr float ArrowMoveTickSeconds = 1.0f / 60.0f;
}

UJY_GameplayAbility_ArrowRain::UJY_GameplayAbility_ArrowRain(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	/* 스킬 중 화살비만 대시로 끊긴다 — 대시를 막지 않고, 대시가 끊는 대상(Ability.Type.Attack)에 넣는다 */
	BlockAbilitiesWithTag.RemoveTag(JYGameplayTags::Ability_Type_Dash);
	FGameplayTagContainer ArrowRainTags = GetAssetTags();
	ArrowRainTags.AddTag(JYGameplayTags::Ability_Type_Attack);
	SetAssetTags(ArrowRainTags);

	HitShape.Type = EJY_HitShapeType::Sphere;
	HitShape.Radius = 300.0f;
}

// [Server] [OwnClient]
/* 비용은 클릭으로 확정할 때 낸다 — 조준만 하고 구르면 쿨타임이 돌지 않는다 */
void UJY_GameplayAbility_ArrowRain::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) //override
{
	if (ensureMsgf(Montage != nullptr && TargetActorClass != nullptr, TEXT("%s에 Montage·TargetActorClass가 없음"), *GetNameSafe(this)) == false)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	SetBowEquipped(true);
	PlayMontageUntilEnd(Montage, PlayRate);
	StartAiming();
}

// [Server] [OwnClient]
/* 엔진 땅 조준 태스크 — 조종 클라가 확정한 지점을 서버로 복제해 양쪽 같은 콜백 (AbilityTask_WaitTargetData.cpp) */
void UJY_GameplayAbility_ArrowRain::StartAiming()
{
	UAbilityTask_WaitTargetData* TargetTask = UAbilityTask_WaitTargetData::WaitTargetData(this, NAME_None, EGameplayTargetingConfirmation::UserConfirmed, TargetActorClass);
	TargetTask->ValidData.AddDynamic(this, &ThisClass::OnTargetConfirmed);
	TargetTask->Cancelled.AddDynamic(this, &ThisClass::OnTargetCancelled);

	/* 서버는 조준 액터를 만들지 않는다(ShouldProduceTargetDataOnServer = false) */
	AGameplayAbilityTargetActor* SpawnedActor = nullptr;
	if (TargetTask->BeginSpawningActor(this, TargetActorClass, OUT SpawnedActor) == true)
	{
		AJY_CursorTargetActor* CursorTargetActor = CastChecked<AJY_CursorTargetActor>(SpawnedActor);
		CursorTargetActor->MaxRange = MaxRange;
		CursorTargetActor->ReticleRadius = HitShape.Radius;
		CursorTargetActor->ReticleColor = FindRainLook().ReticleColor;
		CursorTargetActor->ReticleClass = ReticleClass;
		TargetTask->FinishSpawningActor(this, SpawnedActor);
	}

	TargetTask->ReadyForActivation();

	if (CurrentActorInfo->IsLocallyControlled() == true)
	{
		FaceCursorWhileAiming();
	}
}

// [OwnClient]
/*
 * 서버는 확정 때 같은 방향으로 돌린다(OnTargetConfirmed) — 조준 중 방향은 내 화면 모습뿐이라 보내지 않는다.
 * 다음 틱 타이머는 전체 시간 감속과 상관없이 매 프레임 불린다
 */
void UJY_GameplayAbility_ArrowRain::FaceCursorWhileAiming()
{
	const FVector CursorDirection = ComputeCursorDirection();
	FaceDirection(CursorDirection);
	AimFaceTimerHandle = GetWorld()->GetTimerManager().SetTimerForNextTick(this, &ThisClass::FaceCursorWhileAiming);
}

// [Server] [OwnClient]
void UJY_GameplayAbility_ArrowRain::OnTargetConfirmed(const FGameplayAbilityTargetDataHandle& TargetData)
{
	const FGameplayAbilityTargetData* FirstData = TargetData.Get(0);
	const FHitResult* HitResult = FirstData != nullptr ? FirstData->GetHitResult() : nullptr;
	if (HitResult == nullptr)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	/* 확정 콜백은 예측 창 안에서 불린다 (AbilityTask_WaitTargetData::OnTargetDataReadyCallback) */
	if (CommitAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo) == false)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	GetWorld()->GetTimerManager().ClearTimer(AimFaceTimerHandle);
	TargetLocation = HitResult->ImpactPoint;
	const FVector AvatarLocation = GetAvatarActorFromActorInfo()->GetActorLocation();
	const FVector ToTarget = TargetLocation - AvatarLocation;
	const FVector TargetDirection = ToTarget.GetSafeNormal2D();
	if (TargetDirection.IsNearlyZero() == false)
	{
		FaceDirection(TargetDirection);
	}

	MontageJumpToSection(FireSectionName);

	/* 화살은 판정 시각에 땅에 닿도록 떨어지는 시간만큼 먼저 띄운다 */
	if (CurrentActorInfo->IsLocallyControlled() == true)
	{
		ActiveRainLook = &FindRainLook();

		/* 활을 놓는 순간은 발사 섹션 몽타주 노티파이가 알린다 (AnimNotify_PlayMontageNotify.cpp BranchingPointNotify) */
		UAnimInstance* AnimInstance = CurrentActorInfo->GetAnimInstance();
		AnimInstance->OnPlayMontageNotifyBegin.AddUniqueDynamic(this, &ThisClass::OnMontageNotifyBegin);

		RemainingArrowLaunches = HitCount;
		/* 첫 지연이 음수면 반복 간격을 첫 지연으로 써서(TimerManager.cpp:691) 0에서 자른다 */
		const float FirstLaunchDelay = FMath::Max(FirstHitDelay - ActiveRainLook->FallSeconds, 0.0f);
		GetWorld()->GetTimerManager().SetTimer(ArrowLaunchTimerHandle, this, &ThisClass::LaunchRainArrows, HitInterval, true, FirstLaunchDelay);
	}

	RemainingHits = HitCount;
	GetWorld()->GetTimerManager().SetTimer(HitTimerHandle, this, &ThisClass::ApplyRainHit, HitInterval, true, FirstHitDelay);
}

// [Server] [OwnClient]
void UJY_GameplayAbility_ArrowRain::OnTargetCancelled(const FGameplayAbilityTargetDataHandle& TargetData)
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}

// [Server] [OwnClient]
void UJY_GameplayAbility_ArrowRain::ApplyRainHit()
{
	const FJY_SkillEntry& SkillEntry = GetCurrentSkillEntry();
	const FRotator AvatarRotation = GetAvatarActorFromActorInfo()->GetActorRotation();
	const FRotator YawRotation(0.0f, AvatarRotation.Yaw, 0.0f);
	const FVector HitCenter = TargetLocation + FVector(0.0f, 0.0f, HitHeight);
	const FTransform HitOrigin(YawRotation, HitCenter);
	ApplyHitInShape(HitShape, HitOrigin, SkillEntry.ActionMultiplier, SkillEntry.SkillTag, SkillEntry.KnockbackSpeed, SkillEntry.KnockbackForce, SkillEntry.KnockbackLiftForce, SkillEntry.StatusGaugeScale, SkillEntry.HitCueTag, SkillEntry.HitCameraShake);

	--RemainingHits;
	if (RemainingHits > 0)
		return;

	GetWorld()->GetTimerManager().ClearTimer(HitTimerHandle);
	SpawnHitActors(SkillEntry.HitSpawnActors, SkillEntry.SkillTag, TargetLocation);
}

// [OwnClient]
const FJY_RainLook& UJY_GameplayAbility_ArrowRain::FindRainLook() const
{
	const FJY_SkillEntry& SkillEntry = GetCurrentSkillEntry();
	const FJY_BlessingEntry* ActionBlessing = FindActionBlessing(SkillEntry.SkillTag);
	if (ActionBlessing == nullptr)
		return DefaultRainLook;

	const FJY_RainLook* ElementRainLook = ElementRainLooks.Find(ActionBlessing->ElementTag);
	return ElementRainLook != nullptr ? *ElementRainLook : DefaultRainLook;
}

// [OwnClient]
/* 원을 화살 수만큼 부채 칸으로 나눠 칸마다 한 발 — 무작위여도 원 전체를 고르게 덮는다. 보이기만 하고 판정은 매번 원 전체 */
void UJY_GameplayAbility_ArrowRain::LaunchRainArrows()
{
	--RemainingArrowLaunches;
	if (RemainingArrowLaunches <= 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(ArrowLaunchTimerHandle);
	}

	if (ActiveRainLook == nullptr || ActiveRainLook->FallEffect == nullptr)
		return;

	UWorld* World = GetWorld();
	const FVector AvatarForward = GetAvatarActorFromActorInfo()->GetActorForwardVector().GetSafeNormal2D();
	const float TiltRadians = FMath::DegreesToRadians(ActiveRainLook->TiltDegrees);
	const FVector FromSky = FVector::UpVector * FMath::Cos(TiltRadians) - AvatarForward * FMath::Sin(TiltRadians);
	const float FallDistance = FallHeight / FMath::Cos(TiltRadians);
	const float SectorRadians = UE_TWO_PI / ArrowsPerHit;
	const float StartRadians = FMath::FRand() * UE_TWO_PI;

	for (int32 ArrowIndex = 0; ArrowIndex < ArrowsPerHit; ++ArrowIndex)
	{
		/* 넓이가 고르게 퍼지도록 반지름은 제곱근 */
		const float ArrowRadians = StartRadians + SectorRadians * (ArrowIndex + FMath::FRand());
		const float ArrowDistance = HitShape.Radius * FMath::Sqrt(FMath::FRand());
		const FVector LandLocation = TargetLocation + FVector(FMath::Cos(ArrowRadians), FMath::Sin(ArrowRadians), 0.0f) * ArrowDistance;

		/* 번개처럼 떨어지는 시간이 없으면 그 자리에 바로 내리꽂고 터진다 — 띄우고 손대지 않아 엔진이 풀에 돌려받는다 */
		if (ActiveRainLook->FallSeconds <= 0.0f)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, ActiveRainLook->FallEffect, LandLocation, FRotator::ZeroRotator, FVector::OneVector, true, true, ENCPoolMethod::AutoRelease);
			if (ActiveRainLook->ImpactEffect != nullptr)
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, ActiveRainLook->ImpactEffect, LandLocation, FRotator::ZeroRotator, FVector::OneVector, true, true, ENCPoolMethod::AutoRelease);
			}
			continue;
		}

		const FVector StartLocation = LandLocation + FromSky * FallDistance;
		StartMovingArrow(ActiveRainLook->FallEffect, StartLocation, LandLocation, ActiveRainLook->FallSeconds, ActiveRainLook->StuckSeconds, ActiveRainLook->FadeSeconds, ActiveRainLook->ImpactEffect);
	}
}

// [OwnClient]
/* 떨어지는 화살과 같은 이펙트를 거꾸로 — 카메라에서 먼 쪽 하늘로 기울여, 어느 방향을 보고 쏴도 화면 위로 빠져나간다 */
void UJY_GameplayAbility_ArrowRain::LaunchShotArrow()
{
	/* 번개처럼 날아오지 않는 모습은 쏘아 올릴 것도 없다 */
	if (ActiveRainLook == nullptr || ActiveRainLook->FallEffect == nullptr || ActiveRainLook->FallSeconds <= 0.0f)
		return;

	const ACharacter* AvatarCharacter = CastChecked<ACharacter>(GetAvatarActorFromActorInfo());
	const FVector StartLocation = AvatarCharacter->GetMesh()->GetSocketLocation(BowSocketName);
	const APlayerCameraManager* CameraManager = CurrentActorInfo->PlayerController->PlayerCameraManager;
	const FVector CameraRotationVector = CameraManager->GetCameraRotation().Vector();
	const FVector AwayFromCamera = CameraRotationVector.GetSafeNormal2D();
	const float TiltRadians = FMath::DegreesToRadians(ActiveRainLook->TiltDegrees);
	const FVector ToSky = FVector::UpVector * FMath::Cos(TiltRadians) + AwayFromCamera * FMath::Sin(TiltRadians);
	const FVector EndLocation = StartLocation + ToSky * ShotRiseDistance;
	StartMovingArrow(ActiveRainLook->FallEffect, StartLocation, EndLocation, ShotRiseSeconds, 0.0f, ActiveRainLook->FadeSeconds, nullptr);
}

// [OwnClient]
/* 날아가는 동안 옮기므로 직접 돌려준다 — 자동 반납이면 다른 화살비가 꺼내 쓴 뒤에도 옮기게 된다 (NiagaraComponentPoolMethodEnum.h AutoRelease) */
void UJY_GameplayAbility_ArrowRain::StartMovingArrow(UNiagaraSystem* ArrowEffect, const FVector& StartLocation, const FVector& EndLocation, float MoveSeconds, float StuckSeconds, float FadeSeconds, UNiagaraSystem* ImpactEffect)
{
	UWorld* World = GetWorld();
	const FVector MoveDirection = EndLocation - StartLocation;
	UNiagaraComponent* ArrowComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, ArrowEffect, StartLocation, MoveDirection.Rotation(), FVector::OneVector, false, true, ENCPoolMethod::ManualRelease);

	/* 화면 밖 등으로 미리 걸러지면 만들지 않는다 (NiagaraFunctionLibrary.h bPreCullCheck) */
	if (ArrowComponent == nullptr)
		return;

	/* 풀에서 꺼낸 것은 지난번 흐려진 값이 남아 있다 */
	ArrowComponent->SetVariableFloat(FadeParameterName, 1.0f);

	FJY_FallingArrow& FallingArrow = FallingArrows.AddDefaulted_GetRef();
	FallingArrow.Component = ArrowComponent;
	FallingArrow.StartLocation = StartLocation;
	FallingArrow.LandLocation = EndLocation;
	FallingArrow.LaunchSeconds = World->GetTimeSeconds();
	FallingArrow.MoveSeconds = MoveSeconds;
	FallingArrow.StuckSeconds = StuckSeconds;
	FallingArrow.FadeSeconds = FadeSeconds;
	FallingArrow.ImpactEffect = ImpactEffect;

	if (World->GetTimerManager().IsTimerActive(ArrowMoveTimerHandle) == false)
	{
		World->GetTimerManager().SetTimer(ArrowMoveTimerHandle, this, &ThisClass::MoveFallingArrows, JY_ArrowRain::ArrowMoveTickSeconds, true);
	}
}

// [OwnClient]
void UJY_GameplayAbility_ArrowRain::OnMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload)
{
	if (NotifyName != ShotNotifyName)
		return;

	LaunchShotArrow();
}

// [OwnClient]
/* Tick 대신 타이머 — 화살이 떠 있는 동안만 돈다. 떨어짐 → 꽂힘(터짐) → 그대로 → 흐려짐 → 풀에 반납 */
void UJY_GameplayAbility_ArrowRain::MoveFallingArrows()
{
	UWorld* World = GetWorld();
	const double NowSeconds = World->GetTimeSeconds();

	for (int32 ArrowIndex = FallingArrows.Num() - 1; ArrowIndex >= 0; --ArrowIndex)
	{
		FJY_FallingArrow& FallingArrow = FallingArrows[ArrowIndex];
		UNiagaraComponent* ArrowComponent = FallingArrow.Component.Get();
		if (ArrowComponent == nullptr)
		{
			FallingArrows.RemoveAtSwap(ArrowIndex);
			continue;
		}

		const float FallSeconds = FallingArrow.MoveSeconds;
		const float FadeStartSeconds = FallSeconds + FallingArrow.StuckSeconds;
		const float EndSeconds = FadeStartSeconds + FallingArrow.FadeSeconds;

		const float ElapsedSeconds = static_cast<float>(NowSeconds - FallingArrow.LaunchSeconds);
		if (ElapsedSeconds < FallSeconds)
		{
			ArrowComponent->SetWorldLocation(FMath::Lerp(FallingArrow.StartLocation, FallingArrow.LandLocation, ElapsedSeconds / FallSeconds));
			continue;
		}

		if (FallingArrow.bLanded == false)
		{
			FallingArrow.bLanded = true;
			ArrowComponent->SetWorldLocation(FallingArrow.LandLocation);

			/* 새 입자(깃털·불꽃·다음 화살)는 그만 만들고, 이미 나온 것만 흐리게 지운다 */
			ArrowComponent->Deactivate();
			if (FallingArrow.ImpactEffect != nullptr)
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, FallingArrow.ImpactEffect, FallingArrow.LandLocation, FRotator::ZeroRotator, FVector::OneVector, true, true, ENCPoolMethod::AutoRelease);
			}
		}

		if (ElapsedSeconds < EndSeconds)
		{
			const float FadeAlpha = FallingArrow.FadeSeconds > 0.0f ? (ElapsedSeconds - FadeStartSeconds) / FallingArrow.FadeSeconds : 1.0f;
			ArrowComponent->SetVariableFloat(FadeParameterName, 1.0f - FMath::Clamp(FadeAlpha, 0.0f, 1.0f));
			continue;
		}

		/* 꺼진 상태로 돌려줘야 바로 풀에 들어간다 — 켜진 채면 끝날 때까지 기다린다 (NiagaraComponent.cpp ReleaseToPool) */
		ArrowComponent->DeactivateImmediate();
		ArrowComponent->ReleaseToPool();
		FallingArrows.RemoveAtSwap(ArrowIndex);
	}

	if (FallingArrows.IsEmpty() == true)
	{
		World->GetTimerManager().ClearTimer(ArrowMoveTimerHandle);
	}
}

// [Server] [OwnClient]
/* 활은 캐릭터 BP에 숨겨 붙여 둔다 — 캐릭터 코드를 건드리지 않고 태그로 찾는다 */
void UJY_GameplayAbility_ArrowRain::SetBowEquipped(bool bEquipped) const
{
	const ACharacter* AvatarCharacter = CastChecked<ACharacter>(GetAvatarActorFromActorInfo());
	USkeletalMeshComponent* CharacterMesh = AvatarCharacter->GetMesh();
	TArray<UActorComponent*> BowComponents = AvatarCharacter->GetComponentsByTag(USceneComponent::StaticClass(), BowComponentTag);
	for (UActorComponent* BowComponent : BowComponents)
	{
		/* BP 부품의 소켓은 BP 편집기 붙이기 칸이라 코드에서 소켓을 정해 붙인다 — 위치·회전 보정은 부품의 상대 값 */
		USceneComponent* BowSceneComponent = CastChecked<USceneComponent>(BowComponent);
		if (BowSceneComponent->GetAttachSocketName() != BowSocketName)
		{
			BowSceneComponent->AttachToComponent(CharacterMesh, FAttachmentTransformRules::KeepRelativeTransform, BowSocketName);
		}
		BowSceneComponent->SetVisibility(bEquipped, true);
	}

	TArray<UActorComponent*> SwordComponents = AvatarCharacter->GetComponentsByTag(USceneComponent::StaticClass(), SwordComponentTag);
	for (UActorComponent* SwordComponent : SwordComponents)
	{
		CastChecked<USceneComponent>(SwordComponent)->SetVisibility(bEquipped == false, true);
	}
}

// [Server] [OwnClient]
/* 구르기로 끊겨도 불린다 — 활을 되돌리고 남은 화살은 떨어지지 않는다 */
void UJY_GameplayAbility_ArrowRain::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) //override
{
	GetWorld()->GetTimerManager().ClearTimer(HitTimerHandle);
	SetBowEquipped(false);

	/* 이미 띄운 화살은 끝까지 흐려지며 사라지게 두고(아래), 남은 화살만 안 띄운다 */
	GetWorld()->GetTimerManager().ClearTimer(ArrowLaunchTimerHandle);
	ActiveRainLook = nullptr;

	/* 애님 인스턴스는 캐릭터 것이라 이 GA가 끝나도 남는다 — 다음 화살비 전까지 다른 몽타주 노티파이를 받지 않게 끊는다 */
	UAnimInstance* AnimInstance = ActorInfo->GetAnimInstance();
	if (AnimInstance != nullptr)
	{
		AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(this, &ThisClass::OnMontageNotifyBegin);
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	/* 엔진이 끝날 때 이 GA의 타이머를 모두 지운다(GameplayAbility.cpp:834) — 아직 사라지는 중인 화살은 다시 돌려 끝까지 흐리게 지운다 */
	if (FallingArrows.IsEmpty() == false)
	{
		GetWorld()->GetTimerManager().SetTimer(ArrowMoveTimerHandle, this, &ThisClass::MoveFallingArrows, JY_ArrowRain::ArrowMoveTickSeconds, true);
	}
}
