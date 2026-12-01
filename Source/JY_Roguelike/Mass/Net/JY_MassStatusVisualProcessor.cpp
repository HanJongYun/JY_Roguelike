#include "Mass/Net/JY_MassStatusVisualProcessor.h"

#include "Combat/JY_StatusEffectData.h"
#include "Mass/JY_MassTypes.h"
#include "Mass/EntityFragments.h"
#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "NiagaraDataChannel.h"
#include "NiagaraDataChannelAccessor.h"
#include "NiagaraDataChannelFunctionLibrary.h"
#include "System/JY_AssetManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_MassStatusVisualProcessor)

namespace JY_MassStatusVisual
{
	/* 매 프레임 쓰면 프레임 수에 따라 입자 양이 달라진다 — 일정 간격으로만 쓴다 */
	constexpr float WriteIntervalSeconds = 0.1f;

	/* 몸통 점 높이 = 키 × 이 배율 (늑대 등 높이) */
	constexpr float BodyCenterHeightRatio = 0.7f;

	/* 세 점 = 몸통에서 앞뒤로 몸 반경 × 이 배율만큼 */
	constexpr float BodyPointRadiusRatio = 1.0f;

	/* 데이터 채널(NDC_JY_MassStatus_*)에 만들어 둔 변수 이름 */
	const FName PositionVariableName(TEXT("Position"));

	const FString DebugSource(TEXT("UJY_MassStatusVisualProcessor"));

	/* 위치들을 데이터 채널에 쓴다 */
	void WriteLocations(const UWorld* World, const UNiagaraDataChannelAsset* Channel, const TArray<FVector>& Locations)
	{
		/* 채널(Islands)이 어느 묶음에 넣을지 위치로 고른다 — 적은 한 방에 모여 있어 첫 적 위치면 된다 */
		const FNiagaraDataChannelSearchParameters SearchParameters(Locations[0]);
		const bool bVisibleToGame = false;
		const bool bVisibleToCPU = true;
		const bool bVisibleToGPU = true;
		UNiagaraDataChannelWriter* Writer = UNiagaraDataChannelLibrary::WriteToNiagaraDataChannel(World, Channel, SearchParameters, Locations.Num(), bVisibleToGame, bVisibleToCPU, bVisibleToGPU, DebugSource);
		if (Writer == nullptr)
			return;

		for (int32 LocationIndex = 0; LocationIndex < Locations.Num(); ++LocationIndex)
		{
			Writer->WritePosition(PositionVariableName, LocationIndex, Locations[LocationIndex]);
		}
	}
}

UJY_MassStatusVisualProcessor::UJY_MassStatusVisualProcessor()
	: EntityQuery(*this)
{
	/* 이펙트는 화면이 있는 쪽만 — 데디 서버는 나이아가라 에셋도 읽지 않는다 */
	ExecutionFlags = static_cast<int32>(EProcessorExecutionFlags::Client);

	/* 이번 프레임에 받은 위치로 써야 이펙트가 적을 따라간다 */
	ProcessingPhase = EMassProcessingPhase::PostPhysics;

	/* 데이터 채널 쓰기(UObject)와 에셋 읽기는 게임 스레드에서만 */
	bRequiresGameThreadExecution = true;
}

void UJY_MassStatusVisualProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) //override
{
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FJY_EnemyVisualFragment>(EMassFragmentAccess::ReadOnly);

	/* 몸 중심 높이용 — 없는 적은 발 위치에 그린다 */
	EntityQuery.AddRequirement<FAgentHeightFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
	EntityQuery.AddRequirement<FAgentRadiusFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
}

/* 데이터 채널의 내용은 프레임이 지나면 사라진다 — 걸려 있는 동안 계속 다시 써야 하고, 안 쓰면 이펙트가 저절로 멈춘다 */
// [OwnClient]
void UJY_MassStatusVisualProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) //override
{
	SecondsSinceLastWrite += Context.GetDeltaTimeSeconds();
	if (SecondsSinceLastWrite < JY_MassStatusVisual::WriteIntervalSeconds)
		return;

	SecondsSinceLastWrite = 0.0f;

	const UJY_StatusEffectData* StatusEffectData = UJY_AssetManager::Get().GetStatusEffectData();
	const int32 StatusCount = FMath::Min(StatusEffectData->StatusEffects.Num(), JY_Mass::MaxStatusCount);

	/* 상태 번호별로 걸린 적의 위치를 두 방식(세 점 / 몸통 한 점)으로 모두 모아 두고, 이펙트마다 고른 쪽을 쓴다 */
	TStaticArray<TArray<FVector>, JY_Mass::MaxStatusCount> BodyPointsByStatus;
	TStaticArray<TArray<FVector>, JY_Mass::MaxStatusCount> BodyCentersByStatus;

	auto CollectStatusLocations = [&BodyPointsByStatus, &BodyCentersByStatus, StatusCount](FMassExecutionContext& ChunkContext)
	{
		const TConstArrayView<FTransformFragment> Transforms = ChunkContext.GetFragmentView<FTransformFragment>();
		const TConstArrayView<FJY_EnemyVisualFragment> Visuals = ChunkContext.GetFragmentView<FJY_EnemyVisualFragment>();
		const TConstArrayView<FAgentHeightFragment> Heights = ChunkContext.GetFragmentView<FAgentHeightFragment>();
		const TConstArrayView<FAgentRadiusFragment> Radii = ChunkContext.GetFragmentView<FAgentRadiusFragment>();

		for (FMassExecutionContext::FEntityIterator EntityIt = ChunkContext.CreateEntityIterator(); EntityIt; ++EntityIt)
		{
			const uint8 StatusFlags = Visuals[EntityIt].StatusFlags;
			if (StatusFlags == 0)
				continue;

			const FTransform& Transform = Transforms[EntityIt].GetTransform();
			const float Height = Heights.IsEmpty() == false ? Heights[EntityIt].Height : 0.0f;
			const float Radius = Radii.IsEmpty() == false ? Radii[EntityIt].Radius : 0.0f;
			const FVector Forward = Transform.GetRotation().GetForwardVector();
			const FVector BodyCenter = Transform.GetLocation() + FVector(0.0f, 0.0f, Height * JY_MassStatusVisual::BodyCenterHeightRatio);
			const FVector BodyOffset = Forward * Radius * JY_MassStatusVisual::BodyPointRadiusRatio;
			const FVector BodyPoints[] = { BodyCenter + BodyOffset, BodyCenter, BodyCenter - BodyOffset };

			for (int32 StatusIndex = 0; StatusIndex < StatusCount; ++StatusIndex)
			{
				const uint8 StatusBit = static_cast<uint8>(1 << StatusIndex);
				if ((StatusFlags & StatusBit) != 0)
				{
					BodyPointsByStatus[StatusIndex].Append(BodyPoints, UE_ARRAY_COUNT(BodyPoints));
					BodyCentersByStatus[StatusIndex].Add(BodyCenter);
				}
			}
		}
	};
	EntityQuery.ForEachEntityChunk(Context, CollectStatusLocations);

	const UWorld* World = EntityManager.GetWorld();
	for (int32 StatusIndex = 0; StatusIndex < StatusCount; ++StatusIndex)
	{
		if (BodyCentersByStatus[StatusIndex].IsEmpty() == true)
			continue;

		for (const FJY_MassBodyEffect& BodyEffect : StatusEffectData->StatusEffects[StatusIndex].MassBodyEffects)
		{
			const UNiagaraDataChannelAsset* Channel = GetOrLoadChannel(BodyEffect.Channel);
			if (Channel == nullptr)
				continue;

			const bool bBodyCenter = BodyEffect.Points == EJY_MassBodyEffectPoints::BodyCenter;
			const TArray<FVector>& Locations = bBodyCenter == true ? BodyCentersByStatus[StatusIndex] : BodyPointsByStatus[StatusIndex];
			JY_MassStatusVisual::WriteLocations(World, Channel, Locations);
		}
	}
}

/* 소프트 참조라 처음 쓸 때 읽는다 — 읽은 것은 UPROPERTY로 잡아 두어 GC에 안 걸리게 한다 */
// [OwnClient]
UNiagaraDataChannelAsset* UJY_MassStatusVisualProcessor::GetOrLoadChannel(const TSoftObjectPtr<UNiagaraDataChannelAsset>& Channel)
{
	UNiagaraDataChannelAsset* LoadedChannel = Channel.Get();
	if (LoadedChannel != nullptr)
		return LoadedChannel;

	LoadedChannel = Channel.LoadSynchronous();
	if (LoadedChannel != nullptr)
	{
		LoadedChannels.Add(LoadedChannel);
	}
	return LoadedChannel;
}
