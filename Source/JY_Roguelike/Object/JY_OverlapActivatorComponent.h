#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "JY_OverlapActivatorComponent.generated.h"

enum class EJY_ObjectState : uint8;

/* 폰(플레이어·적)이 닿으면 물체를 발동 (화염판) — 감지 모양은 BP에서 붙인 충돌체가 정한다 */
UCLASS(ClassGroup = (JY), meta = (BlueprintSpawnableComponent))
class UJY_OverlapActivatorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UJY_OverlapActivatorComponent();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOwnerBeginOverlap(AActor* OverlappedActor, AActor* OtherActor);

	/* 다시 Idle이 됐을 때 이미 올라와 있는 폰이 있으면 다시 발동 */
	void HandleStateChanged(EJY_ObjectState NewState);

	/* 감지 충돌체 위에 Mass 적이 있으면 발동 */
	void CheckMassEnemiesOnTrigger();

private:
	/* 설정값 (BP 컴포넌트 Details) */

	/* Mass 적이 올라왔는지 보는 간격 (초) — Mass 적은 충돌체가 없어 겹침 신호가 안 온다 */
	UPROPERTY(EditAnywhere, Category = "JY|Activator", Meta = (ClampMin = "0.01"))
	float MassCheckIntervalSeconds = 0.1f;

	FTimerHandle MassCheckTimerHandle;
};
