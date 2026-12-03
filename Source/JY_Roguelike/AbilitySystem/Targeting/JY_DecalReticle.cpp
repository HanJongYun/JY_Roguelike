#include "AbilitySystem/Targeting/JY_DecalReticle.h"
#include "Components/DecalComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_DecalReticle)

namespace JY_DecalReticle
{
	/* 위아래로 바닥을 찾는 데칼 두께 (cm) */
	static constexpr float DecalHalfHeight = 150.0f;
}

AJY_DecalReticle::AJY_DecalReticle(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	/* 부모 Tick이 액터를 소유자 쪽으로 돌린다(FaceTowardSource) — 데칼 기울기는 자식에 둔다 */
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	RingDecal = CreateDefaultSubobject<UDecalComponent>(TEXT("RingDecal"));
	RingDecal->SetupAttachment(Root);

	/* 데칼은 X축으로 투사 — 아래를 보게 */
	RingDecal->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
}

// [OwnClient]
void AJY_DecalReticle::SetRadius(float Radius)
{
	RingDecal->DecalSize = FVector(JY_DecalReticle::DecalHalfHeight, Radius, Radius);
	RingDecal->MarkRenderStateDirty();
}

// [OwnClient]
/* 조준 액터는 조준할 때마다 새로 스폰돼 재질 인스턴스도 그때 한 번 만든다 */
void AJY_DecalReticle::SetColor(const FLinearColor& Color)
{
	UMaterialInstanceDynamic* RingMaterial = RingDecal->CreateDynamicMaterialInstance();
	RingMaterial->SetVectorParameterValue(ColorParameterName, Color);
}
