#include "Object/Actions/JY_GlowRampAction.h"
#include "Object/JY_Object.h"
#include "Components/MeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_GlowRampAction)

// [Client]
/* 재질의 Time 노드는 월드 시각이라(SceneView.cpp:2891 GameTime) 시작 시각만 한 번 넣으면 재질이 알아서 밝아진다 — Tick 없음 */
void UJY_GlowRampAction::OnClientEnter(AJY_Object* Object, bool bCatchUp) //override
{
	if (GlowMaterial == nullptr)
		return;

	UMeshComponent* MeshPart = FindPart<UMeshComponent>(Object, MeshPartTag);
	if (MeshPart == nullptr)
		return;

	const float GlowSeconds = Object->GetActivationDelay();

	/* 늦게 받은 상태면 이미 다 달아오른 모습으로 */
	const float WorldSeconds = GetWorld()->GetTimeSeconds();
	const float StartTime = bCatchUp == true ? WorldSeconds - GlowSeconds : WorldSeconds;

	UMaterialInstanceDynamic* GlowInstance = UMaterialInstanceDynamic::Create(GlowMaterial, MeshPart);
	GlowInstance->SetScalarParameterValue(StartTimeParameterName, StartTime);
	GlowInstance->SetScalarParameterValue(DurationParameterName, GlowSeconds);
	MeshPart->SetOverlayMaterial(GlowInstance);
}

// [Client]
void UJY_GlowRampAction::OnClientExit(AJY_Object* Object) //override
{
	UMeshComponent* MeshPart = FindPart<UMeshComponent>(Object, MeshPartTag);
	if (MeshPart == nullptr)
		return;

	MeshPart->SetOverlayMaterial(nullptr);
}
