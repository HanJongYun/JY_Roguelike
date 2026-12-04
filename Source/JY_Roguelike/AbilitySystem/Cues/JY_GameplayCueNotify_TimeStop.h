#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Static.h"
#include "JY_GameplayCueNotify_TimeStop.generated.h"

class AJY_PlayerCameraManager;
class UCameraModifier;

/* 시간 멈춤 동안 내 화면 연출 — 카메라 연출들을 켜고 끈다. 태그는 GCN_JY_TimeStop BP에서 */
UCLASS(Abstract)
class UJY_GameplayCueNotify_TimeStop : public UGameplayCueNotify_Static
{
	GENERATED_BODY()

public:
	UJY_GameplayCueNotify_TimeStop();

public:
	virtual bool OnActive_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;
	virtual bool OnRemove_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;

private:
	/* 대상(내 캐릭터)을 조종하는 플레이어의 카메라. 남의 캐릭터면 nullptr */
	static AJY_PlayerCameraManager* FindCameraManager(AActor* MyTarget);

protected:
	/* 설정값 — GCN_JY_TimeStop */

	/* 멈춘 동안 켤 카메라 연출 (다가감·회색 등) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|TimeStop")
	TArray<TSubclassOf<UCameraModifier>> CameraEffects;
};
