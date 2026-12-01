#pragma once

#include "CoreMinimal.h"
#include "MassUpdateSkinnedMeshProcessor.h"
#include "JY_MassEnemySkinnedMeshUpdateProcessor.generated.h"

/* 적 메시 위치를 그리기 목록에 넣을 때 상태이상 몸 색도 같이 넣는다 */
UCLASS()
class UJY_MassEnemySkinnedMeshUpdateProcessor : public UMassUpdateInstancedSkinnedMeshProcessor
{
	GENERATED_BODY()

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	/* 상태 비트 조합(0~255)마다 섞은 색을 처음 한 번 계산해 둔다 */
	void BuildBodyColorTable();

private:
	/* 번호 = StatusFlags 값, RGB = 섞은 색, A = 세기 */
	TArray<FVector4f> BodyColorByFlags;
};
