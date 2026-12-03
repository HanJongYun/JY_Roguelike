#include "AbilitySystem/Targeting/JY_CursorTargetActor.h"
#include "AbilitySystem/Targeting/JY_DecalReticle.h"
#include "GameFramework/PlayerController.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_CursorTargetActor)

namespace JY_CursorTarget
{
	/* 바닥 찾기 — 지점 위에서 아래로 (cm) */
	static constexpr float FloorTraceUp = 500.0f;
	static constexpr float FloorTraceDown = 2000.0f;
}

AJY_CursorTargetActor::AJY_CursorTargetActor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	/* 조준은 내 화면에서만 — 서버는 확정된 지점만 받는다 (AbilityTask_WaitTargetData가 복제) */
	ShouldProduceTargetDataOnServer = false;
}

// [OwnClient]
void AJY_CursorTargetActor::StartTargeting(UGameplayAbility* InAbility) //override
{
	Super::StartTargeting(InAbility);

	AJY_DecalReticle* DecalReticle = Cast<AJY_DecalReticle>(ReticleActor.Get());
	if (DecalReticle != nullptr)
	{
		DecalReticle->SetRadius(ReticleRadius);
		DecalReticle->SetColor(ReticleColor);
	}
}

// [OwnClient] 엔진 GroundTrace는 화면 가운데(카메라 정면)를 겨눠서 쿼터뷰에선 마우스로 바꾼다 (GameplayAbilityTargetActor_GroundTrace.cpp:153)
FHitResult AJY_CursorTargetActor::PerformTrace(AActor* InSourceActor) //override
{
	const FVector SourceLocation = InSourceActor->GetActorLocation();
	const float FootHeight = SourceLocation.Z - InSourceActor->GetSimpleCollisionHalfHeight();

	/* 커서 광선 ∩ 발 높이 평면 — 벽·적 위에 커서가 있어도 지점이 튀지 않게 (UJY_GameplayAbility::ComputeCursorDirection과 같은 방식) */
	FVector AimPoint = SourceLocation;
	FVector RayOrigin;
	FVector RayDirection;
	if (PrimaryPC != nullptr && PrimaryPC->DeprojectMousePositionToWorld(OUT RayOrigin, OUT RayDirection) == true)
	{
		const FPlane FootPlane(FVector(0.0f, 0.0f, FootHeight), FVector::UpVector);
		AimPoint = FMath::RayPlaneIntersection(RayOrigin, RayDirection, FootPlane);
	}

	const FVector ToAim = AimPoint - SourceLocation;
	const FVector ToAimFlat(ToAim.X, ToAim.Y, 0.0f);
	const FVector ClampedFlat = ToAimFlat.GetClampedToMaxSize(MaxRange);
	const FVector ClampedPoint(SourceLocation.X + ClampedFlat.X, SourceLocation.Y + ClampedFlat.Y, FootHeight);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(JY_CursorTargetActor), false);
	Params.AddIgnoredActor(InSourceActor);
	const FVector TraceStart = ClampedPoint + FVector(0.0f, 0.0f, JY_CursorTarget::FloorTraceUp);
	const FVector TraceEnd = ClampedPoint - FVector(0.0f, 0.0f, JY_CursorTarget::FloorTraceDown);
	FHitResult FloorHit;
	const bool bFloorFound = GetWorld()->LineTraceSingleByObjectType(OUT FloorHit, TraceStart, TraceEnd, FCollisionObjectQueryParams(ECC_WorldStatic), Params);
	if (bFloorFound == false)
	{
		FloorHit.Location = ClampedPoint;
		FloorHit.ImpactPoint = ClampedPoint;
	}
	FloorHit.TraceEnd = FloorHit.ImpactPoint;

	bLastTraceWasGood = true;
	AGameplayAbilityWorldReticle* LocalReticleActor = ReticleActor.Get();
	if (LocalReticleActor != nullptr)
	{
		LocalReticleActor->SetActorLocation(FloorHit.ImpactPoint);
	}

	return FloorHit;
}
