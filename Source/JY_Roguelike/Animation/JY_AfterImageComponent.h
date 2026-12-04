#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "JY_AfterImageComponent.generated.h"

class UMaterialInterface;
class UPoseableMeshComponent;

/* 잔상 — 지금 자세를 복사한 메시를 그 자리에 잠깐 남긴다. 메시는 미리 만든 묶음을 돌려 쓴다 */
UCLASS()
class UJY_AfterImageComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UJY_AfterImageComponent();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

public:
	/* [OwnClient] [SimulatedProxy] 잔상 남기기 시작 — Interval마다 하나, 하나는 Lifetime 초 동안 보임 */
	void StartAfterImage(UMaterialInterface* Material, float Interval, float Lifetime);

	/* [OwnClient] [SimulatedProxy] 새 잔상을 그만 남긴다 — 남은 것은 수명대로 사라진다 */
	void StopAfterImage();

private:
	/* 처음 쓸 때 메시 묶음을 만든다 */
	void CreatePool();

	/* 다음 메시에 지금 자세를 복사해 보이게 */
	void ShowAfterImage();

protected:
	/* 설정값 — 캐릭터 BP 컴포넌트 디테일 */

	/* 동시에 보일 수 있는 잔상 수 */
	UPROPERTY(EditDefaultsOnly, Category = "JY", Meta = (ClampMin = "1"))
	int32 PoolSize = 10;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPoseableMeshComponent>> AfterImagePool;

	/* 묶음 번호별 남은 수명 (0 이하 = 숨김) */
	TArray<float> SecondsLeft;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> AfterImageMaterial;

	int32 NextPoolIndex = 0;

	float SpawnInterval = 0.04f;

	float AfterImageSeconds = 0.25f;

	float SecondsToNextSpawn = 0.0f;

	bool bSpawning = false;
};
