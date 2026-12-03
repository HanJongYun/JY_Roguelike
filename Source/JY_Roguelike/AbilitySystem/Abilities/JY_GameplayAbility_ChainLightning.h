#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/JY_GameplayAbility.h"
#include "Combat/JY_CombatTypes.h"
#include "JY_GameplayAbility_ChainLightning.generated.h"

class UNiagaraSystem;

/* 감전 축복 — 맞은 적 주변 몇 마리에 번개가 튐. 축복 표의 맞힘 이벤트(Event.Blessing.ChainLightning)로 발동 */
UCLASS(Abstract)
class UJY_GameplayAbility_ChainLightning : public UJY_GameplayAbility
{
	GENERATED_BODY()

public:
	UJY_GameplayAbility_ChainLightning(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

private:
	/* [Server] [OwnClient] 맞은 자리 하나에서 주변 적에게 튐 — 서버는 피해, 조종 클라는 번개 이펙트 */
	void ChainFrom(const FVector& SourceLocation) const;

protected:
	/* 설정값 — GA_JY_Blessing_ChainLightning 의 Class Defaults */

	/* 튈 적을 찾는 반지름 (cm) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ChainLightning", Meta = (ClampMin = "0"))
	float ChainRadius = 500.0f;

	/* 맞은 적 하나에서 튀는 수 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ChainLightning", Meta = (ClampMin = "1"))
	int32 ChainCount = 3;

	/* 튄 번개의 행동 배율 (만분율, 10000 = 공격력 그대로) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ChainLightning", Meta = (ClampMin = "0"))
	int32 ActionMultiplier = 3000;

	/* 피해 속성 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ChainLightning", Meta = (Categories = "Element"))
	FGameplayTag ElementTag;

	/* 맞은 적 피격 연출 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ChainLightning", Meta = (Categories = "GameplayCue"))
	FGameplayTag HitCueTag;

	/* 적 사이 번개 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ChainLightning")
	TObjectPtr<UNiagaraSystem> BeamEffect;

	/* 끝점을 받는 나이아가라 위치 변수 (NS_TeslaCoil = PositionTarget) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ChainLightning")
	FName BeamEndParameter = TEXT("PositionTarget");

	/* 번개가 보이는 시간 (초) — 계속 도는 이펙트(NS_TeslaCoil)라 이 시간 뒤 끈다 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|ChainLightning", Meta = (ClampMin = "0.05"))
	float BeamSeconds = 0.3f;
};
