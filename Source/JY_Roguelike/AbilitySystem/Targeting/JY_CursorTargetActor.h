#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetActor_GroundTrace.h"
#include "JY_CursorTargetActor.generated.h"

/* 마우스가 가리키는 바닥 지점 조준 (최대 거리 안으로 당김) — 조준 원은 ReticleClass */
UCLASS(Blueprintable)
class AJY_CursorTargetActor : public AGameplayAbilityTargetActor_GroundTrace
{
	GENERATED_BODY()

public:
	AJY_CursorTargetActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

public:
	virtual void StartTargeting(UGameplayAbility* InAbility) override;

protected:
	virtual FHitResult PerformTrace(AActor* InSourceActor) override;

public:
	/* 설정값 — 쓰는 GA가 스폰 직후 넣는다 */

	/* 몸에서 이보다 멀면 이 거리로 당김 (cm) */
	float MaxRange = 800.0f;

	/* 조준 원 반지름 (cm) — 판정 반경과 같게 */
	float ReticleRadius = 300.0f;

	/* 조준 원 색 — 축복 속성에 따라 */
	FLinearColor ReticleColor = FLinearColor::White;
};
