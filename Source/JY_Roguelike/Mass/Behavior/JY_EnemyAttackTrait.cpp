#include "Mass/Behavior/JY_EnemyAttackTrait.h"

#include "MassEntityTemplateRegistry.h"
#include "MassEntityUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_EnemyAttackTrait)

/* 같은 값은 적 종류끼리 하나를 같이 쓴다 — 거리값과 같은 방식 (UJY_EnemyNavigationTrait) */
void UJY_EnemyAttackTrait::BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const //override
{
	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(World);
	const FConstSharedStruct AttackParamsFragment = EntityManager.GetOrCreateConstSharedFragment(AttackParams);
	BuildContext.AddConstSharedFragment(AttackParamsFragment);
}
