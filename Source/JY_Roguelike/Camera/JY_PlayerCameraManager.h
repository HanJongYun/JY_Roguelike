#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "JY_PlayerCameraManager.generated.h"

class UCameraModifier;

/* 카메라 연출 통로 — 연출(카메라 모디파이어)을 켜고 끄는 요청만 받는다. 게임 시간이 느려져도 카메라는 실제 시간으로 돈다 */
UCLASS()
class AJY_PlayerCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()

protected:
	virtual void UpdateCamera(float DeltaTime) override;

public:
	/* [OwnClient] 연출 켜기 — Seconds > 0이면 그 시간(실제 초) 뒤 저절로 꺼짐 */
	void AddCameraEffect(TSubclassOf<UCameraModifier> EffectClass, float Seconds = 0.0f);

	/* [OwnClient] 연출 끄기 — 연출의 AlphaOutTime 동안 빠진다 */
	void RemoveCameraEffect(TSubclassOf<UCameraModifier> EffectClass);

private:
	/* 시간이 정해진 연출과 남은 실제 초 */
	UPROPERTY(Transient)
	TMap<TObjectPtr<UCameraModifier>, float> TimedEffectSeconds;
};
