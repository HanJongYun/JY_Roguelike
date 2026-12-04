#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "JY_CameraModifier_Flash.generated.h"

/* 흰 번쩍임 — 화면 색을 크게 올린다 */
UCLASS()
class UJY_CameraModifier_Flash : public UCameraModifier
{
	GENERATED_BODY()

public:
	UJY_CameraModifier_Flash();

protected:
	virtual void ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings) override;

protected:
	/* 설정값 — 켜 둘 시간은 켜는 쪽(JY Camera Effect 노티파이)이 정한다 */

	/* 번쩍임 밝기 (화면 색 배율) */
	UPROPERTY(EditDefaultsOnly, Category = "JY", Meta = (ClampMin = "1"))
	float Brightness = 4.0f;
};
