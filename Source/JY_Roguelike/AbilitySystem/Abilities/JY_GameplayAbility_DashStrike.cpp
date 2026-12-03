#include "AbilitySystem/Abilities/JY_GameplayAbility_DashStrike.h"
#include "AbilitySystem/JY_AbilitySystemComponent.h"
#include "Combat/JY_CombatQuerySubsystem.h"
#include "Mass/Core/JY_MassEnemySubsystem.h"
#include "System/JY_GameplayTags.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_GameplayAbility_DashStrike)

namespace JY_DashStrike
{
	/* 카메라 다가가기 갱신 간격 (초) — 60번/초 */
	static constexpr float ZoomTickSeconds = 1.0f / 60.0f;
}

// [Server] [OwnClient]
void UJY_GameplayAbility_DashStrike::OnSkillStarted() //override
{
	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	StartLocation = AvatarActor->GetActorLocation();

	/* 잔상은 돌진 시작부터 시간 멈춤까지 */
	if (CurrentActorInfo->IsLocallyControlled() == true && bAfterImage == true && AfterImageMaterial != nullptr)
	{
		GetWorld()->GetTimerManager().SetTimer(AfterImageTimerHandle, this, &ThisClass::SpawnAfterImage, AfterImageInterval, true, 0.0f);
	}
}

// [Server] [OwnClient]
/* 돌진이 지나간 자리 + 도착한 몸 앞 칼 길이를 벤다 — 원점을 시작 위치로 옮기고 경로 방향으로 뻗은 상자. 벽에 막혀 거의 안 움직였으면 몸 앞 */
FJY_HitShape UJY_GameplayAbility_DashStrike::MakeHitShapeForEvent(int32 EventIndex, FTransform& InOutOrigin) const //override
{
	const FVector CurrentLocation = InOutOrigin.GetLocation();
	const FVector Path = CurrentLocation - StartLocation;
	const FVector Path2D(Path.X, Path.Y, 0.0f);

	FJY_HitShape PathShape;
	PathShape.Type = EJY_HitShapeType::Box;
	PathShape.Width = PathWidth;
	PathShape.Length = Path2D.Size() + FrontReach;

	if (Path2D.IsNearlyZero() == false)
	{
		const FRotator PathRotation = Path2D.Rotation();
		InOutOrigin = FTransform(PathRotation, StartLocation);
	}
	return PathShape;
}

// [Server] [OwnClient]
void UJY_GameplayAbility_DashStrike::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) //override
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	/* 적 시간·회색 화면은 서버가 정해 큐로 내려보내고, 나머지 연출은 조종 클라가 노티파이를 직접 받아 띄운다 */
	if (TimeStopCueTag.IsValid() == false)
		return;

	UAbilityTask_WaitGameplayEvent* StartTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, JYGameplayTags::Event_Skill_TimeStop_Start, nullptr, false);
	StartTask->EventReceived.AddDynamic(this, &ThisClass::OnTimeStopStartEvent);
	StartTask->ReadyForActivation();

	UAbilityTask_WaitGameplayEvent* EndTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, JYGameplayTags::Event_Skill_TimeStop_End, nullptr, false);
	EndTask->EventReceived.AddDynamic(this, &ThisClass::OnTimeStopEndEvent);
	EndTask->ReadyForActivation();
}

// [Server] [OwnClient]
/* 전체 시간(SetGlobalTimeDilation) 대신 Mass 적만 — 내 동작·타이머는 그대로 */
void UJY_GameplayAbility_DashStrike::OnTimeStopStartEvent(FGameplayEventData Payload)
{
	if (CurrentActorInfo->IsLocallyControlled() == true)
	{
		StartTimeStopPresentation();
	}

	if (CurrentActorInfo->IsNetAuthority() == false || bTimeStopped == true)
		return;

	bTimeStopped = true;
	UJY_MassEnemySubsystem* MassEnemySubsystem = GetWorld()->GetSubsystem<UJY_MassEnemySubsystem>();
	MassEnemySubsystem->SetEnemyTimeScale(TimeStopScale);

	FGameplayCueParameters CueParameters;
	CueParameters.RawMagnitude = TimeStopScale;
	UJY_AbilitySystemComponent* JYASC = GetJYAbilitySystemComponentFromActorInfo();
	JYASC->AddGameplayCue(TimeStopCueTag, CueParameters);
}

// [Server] [OwnClient]
void UJY_GameplayAbility_DashStrike::OnTimeStopEndEvent(FGameplayEventData Payload)
{
	if (CurrentActorInfo->IsLocallyControlled() == true)
	{
		PlayReleasePresentation();
	}

	if (CurrentActorInfo->IsNetAuthority() == true)
	{
		StopTimeStop();
	}
}

// [Server]
void UJY_GameplayAbility_DashStrike::StopTimeStop()
{
	if (bTimeStopped == false)
		return;

	bTimeStopped = false;
	UJY_MassEnemySubsystem* MassEnemySubsystem = GetWorld()->GetSubsystem<UJY_MassEnemySubsystem>();
	MassEnemySubsystem->SetEnemyTimeScale(1.0f);

	UJY_AbilitySystemComponent* JYASC = GetJYAbilitySystemComponentFromActorInfo();
	JYASC->RemoveGameplayCue(TimeStopCueTag);
}

// [OwnClient]
/* 베일 적 = 지금까지 지나간 경로 상자 안 적 — 타격 판정과 같은 모양 */
void UJY_GameplayAbility_DashStrike::StartTimeStopPresentation()
{
	UWorld* World = GetWorld();
	World->GetTimerManager().ClearTimer(AfterImageTimerHandle);

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	FTransform PathOrigin = GetAvatarHitOrigin();
	const FJY_HitShape PathShape = MakeHitShapeForEvent(0, OUT PathOrigin);
	const UJY_CombatQuerySubsystem* CombatQuery = World->GetSubsystem<UJY_CombatQuerySubsystem>();
	TArray<FJY_CombatTarget> Targets;
	CombatQuery->FindTargets(PathShape, PathOrigin, AvatarActor, OUT Targets);

	MarkedLocations.Reset();
	for (const FJY_CombatTarget& Target : Targets)
	{
		MarkedLocations.Add(Target.Location);
		if (bMarkTargets == false || MarkEffect == nullptr)
			continue;

		UNiagaraComponent* MarkComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, MarkEffect, Target.Location);
		MarkComponents.Add(MarkComponent);
	}

	if (bZoomIn == false)
		return;

	USpringArmComponent* CameraBoom = AvatarActor->FindComponentByClass<USpringArmComponent>();
	if (CameraBoom == nullptr)
		return;

	ZoomStartArmLength = CameraBoom->TargetArmLength;
	ZoomStartSeconds = World->GetTimeSeconds();
	World->GetTimerManager().SetTimer(ZoomTimerHandle, this, &ThisClass::TickZoom, JY_DashStrike::ZoomTickSeconds, true);
}

// [OwnClient]
/* Tick 대신 타이머 — 멈춘 0.5초 동안만 돈다 */
void UJY_GameplayAbility_DashStrike::TickZoom()
{
	USpringArmComponent* CameraBoom = GetAvatarActorFromActorInfo()->FindComponentByClass<USpringArmComponent>();
	const double ElapsedSeconds = GetWorld()->GetTimeSeconds() - ZoomStartSeconds;
	const float ZoomAlpha = FMath::Clamp(static_cast<float>(ElapsedSeconds) / ZoomSeconds, 0.0f, 1.0f);
	const float EasedAlpha = FMath::InterpEaseOut(0.0f, 1.0f, ZoomAlpha, 2.0f);
	CameraBoom->TargetArmLength = FMath::Lerp(ZoomStartArmLength, ZoomStartArmLength * ZoomArmLengthScale, EasedAlpha);
}

// [OwnClient]
void UJY_GameplayAbility_DashStrike::PlayReleasePresentation()
{
	UWorld* World = GetWorld();
	AActor* AvatarActor = GetAvatarActorFromActorInfo();

	if (ReleaseCameraShake != nullptr)
	{
		APlayerCameraManager* CameraManager = CurrentActorInfo->PlayerController->PlayerCameraManager;
		CameraManager->StartCameraShake(ReleaseCameraShake);
	}

	/* 화면 색을 잠깐 크게 올렸다 되돌린다 — 회색 큐(채도)와 다른 칸이라 겹쳐도 된다 */
	UCameraComponent* CameraComponent = AvatarActor->FindComponentByClass<UCameraComponent>();
	if (bReleaseFlash == true && CameraComponent != nullptr)
	{
		CameraComponent->PostProcessSettings.bOverride_ColorGain = true;
		CameraComponent->PostProcessSettings.ColorGain = FVector4(FlashBrightness, FlashBrightness, FlashBrightness, 1.0f);
		auto EndFlash = [CameraComponent]()
		{
			CameraComponent->PostProcessSettings.bOverride_ColorGain = false;
		};
		FTimerHandle FlashTimerHandle;
		World->GetTimerManager().SetTimer(FlashTimerHandle, FTimerDelegate::CreateWeakLambda(CameraComponent, EndFlash), FlashSeconds, false);
	}

	/* 짧은 멈춤은 내 모션만 — 이동·판정은 그대로 */
	USkeletalMeshComponent* AvatarMesh = CastChecked<ACharacter>(AvatarActor)->GetMesh();
	if (ReleaseHitStopSeconds > 0.0f)
	{
		AvatarMesh->GlobalAnimRateScale = 0.0f;
		auto EndHitStop = [AvatarMesh]()
		{
			AvatarMesh->GlobalAnimRateScale = 1.0f;
		};
		FTimerHandle HitStopTimerHandle;
		World->GetTimerManager().SetTimer(HitStopTimerHandle, FTimerDelegate::CreateWeakLambda(AvatarMesh, EndHitStop), ReleaseHitStopSeconds, false);
	}

	if (bSlashMarks == true && SlashMarkEffect != nullptr)
	{
		for (int32 MarkIndex = 0; MarkIndex < MarkedLocations.Num(); ++MarkIndex)
		{
			const FVector MarkLocation = MarkedLocations[MarkIndex];
			UNiagaraSystem* SlashEffect = SlashMarkEffect;
			auto SpawnSlashMark = [World, SlashEffect, MarkLocation]()
			{
				const FRotator RandomRotation(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f);
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, SlashEffect, MarkLocation, RandomRotation);
			};
			const float Delay = SlashMarkInterval * MarkIndex;
			if (Delay <= 0.0f)
			{
				SpawnSlashMark();
				continue;
			}

			FTimerHandle SlashTimerHandle;
			World->GetTimerManager().SetTimer(SlashTimerHandle, FTimerDelegate::CreateWeakLambda(World, SpawnSlashMark), Delay, false);
		}
	}

	StopPresentation();
}

// [OwnClient]
/* 카메라는 칼 넣는 순간 한 번에 돌아온다 — 베이는 타격감 */
void UJY_GameplayAbility_DashStrike::StopPresentation()
{
	UWorld* World = GetWorld();
	World->GetTimerManager().ClearTimer(AfterImageTimerHandle);
	World->GetTimerManager().ClearTimer(ZoomTimerHandle);

	for (UNiagaraComponent* MarkComponent : MarkComponents)
	{
		if (MarkComponent != nullptr)
		{
			MarkComponent->Deactivate();
		}
	}
	MarkComponents.Reset();

	if (ZoomStartArmLength <= 0.0f)
		return;

	USpringArmComponent* CameraBoom = GetAvatarActorFromActorInfo()->FindComponentByClass<USpringArmComponent>();
	CameraBoom->TargetArmLength = ZoomStartArmLength;
	ZoomStartArmLength = 0.0f;
}

// [OwnClient]
/* 캐릭터에 붙이지 않은 자세 복사본 — 그 자리에 남아 있다가 지워진다 */
void UJY_GameplayAbility_DashStrike::SpawnAfterImage()
{
	ACharacter* AvatarCharacter = CastChecked<ACharacter>(GetAvatarActorFromActorInfo());
	USkeletalMeshComponent* AvatarMesh = AvatarCharacter->GetMesh();

	UPoseableMeshComponent* AfterImage = NewObject<UPoseableMeshComponent>(AvatarCharacter);
	AfterImage->SetSkinnedAssetAndUpdate(AvatarMesh->GetSkeletalMeshAsset());
	AfterImage->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AfterImage->SetCastShadow(false);
	AfterImage->RegisterComponent();
	AfterImage->SetWorldTransform(AvatarMesh->GetComponentTransform());
	AfterImage->CopyPoseFromSkeletalComponent(AvatarMesh);

	const int32 MaterialCount = AfterImage->GetNumMaterials();
	for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
	{
		AfterImage->SetMaterial(MaterialIndex, AfterImageMaterial);
	}

	auto RemoveAfterImage = [AfterImage]()
	{
		AfterImage->DestroyComponent();
	};
	FTimerHandle RemoveTimerHandle;
	GetWorld()->GetTimerManager().SetTimer(RemoveTimerHandle, FTimerDelegate::CreateWeakLambda(AfterImage, RemoveAfterImage), AfterImageSeconds, false);
}

// [Server] [OwnClient]
/* 구르기로 끊겨도 적 시간·연출을 되돌린다 */
void UJY_GameplayAbility_DashStrike::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) //override
{
	if (ActorInfo->IsNetAuthority() == true)
	{
		StopTimeStop();
	}

	if (ActorInfo->IsLocallyControlled() == true)
	{
		StopPresentation();
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
