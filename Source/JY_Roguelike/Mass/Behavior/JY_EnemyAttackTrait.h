#pragma once

#include "CoreMinimal.h"
#include "Mass/JY_MassTypes.h"
#include "MassEntityTraitBase.h"
#include "JY_EnemyAttackTrait.generated.h"

/* 플레이어를 공격하는 적 — 공격 수치를 붙인다 (서버 Config에만) */
UCLASS(meta = (DisplayName = "JY Enemy Attack"))
class UJY_EnemyAttackTrait : public UMassEntityTraitBase
{
	GENERATED_BODY()

protected:
	virtual void BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const override;

protected:
	/* 설정값 — DA_MassEnemy_* 의 이 Trait에서 적 종류마다 정한다 */

	UPROPERTY(EditAnywhere, Category = "JY")
	FJY_EnemyAttackParams AttackParams;
};
