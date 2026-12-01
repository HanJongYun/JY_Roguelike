#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "JY_MassStatusVisualProcessor.generated.h"

class UNiagaraDataChannelAsset;

/* 상태이상이 걸린 클라 적의 위치를 상태별 데이터 채널에 써서 몸 이펙트를 그리게 한다 */
UCLASS()
class UJY_MassStatusVisualProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UJY_MassStatusVisualProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	/* 몸 이펙트의 데이터 채널을 처음 쓸 때 읽어 온다. 에셋에 채널이 비어 있으면 nullptr */
	UNiagaraDataChannelAsset* GetOrLoadChannel(const TSoftObjectPtr<UNiagaraDataChannelAsset>& Channel);

private:
	FMassEntityQuery EntityQuery;

	/* 마지막으로 쓴 뒤 지난 시간 (초) */
	float SecondsSinceLastWrite = 0.0f;

	/* 읽어 온 데이터 채널 — 소프트 참조는 GC를 막지 않아 여기서 잡아 둔다 */
	UPROPERTY()
	TArray<TObjectPtr<UNiagaraDataChannelAsset>> LoadedChannels;
};
