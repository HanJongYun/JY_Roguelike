#include "Mass/Net/JY_MassEnemySkinnedMeshUpdateProcessor.h"

#include "Combat/JY_StatusEffectData.h"
#include "Mass/JY_MassTypes.h"
#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "MassRepresentationFragments.h"
#include "MassRepresentationSubsystem.h"
#include "MassSkinnedMeshRepresentationTypes.h"
#include "System/JY_AssetManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_MassEnemySkinnedMeshUpdateProcessor)

void UJY_MassEnemySkinnedMeshUpdateProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) //override
{
	Super::ConfigureQueries(EntityManager);

	EntityQuery.AddRequirement<FJY_EnemyVisualFragment>(EMassFragmentAccess::ReadOnly);
}

/*
 * 엔진 UMassUpdateInstancedSkinnedMeshProcessor::Execute와 같은 순서로 위치를 넣고, 바로 뒤에 색을 넣는다.
 * 색 목록은 위치 목록과 같은 순서로 쌓여야 인스턴스와 짝이 맞는다 (MassVisualizationComponent.cpp:698)
 */
// [OwnClient]
void UJY_MassEnemySkinnedMeshUpdateProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) //override
{
	if (BodyColorByFlags.IsEmpty() == true)
	{
		BuildBodyColorTable();
	}

	auto UpdateMeshes = [this](FMassExecutionContext& ChunkContext)
	{
		UMassRepresentationSubsystem* RepresentationSubsystem = ChunkContext.GetSharedFragment<FMassRepresentationSubsystemSharedFragment>().RepresentationSubsystem;
		FMassInstancedSkinnedMeshInfoArrayView SkinnedMeshInfos = RepresentationSubsystem->GetMutableInstancedSkinnedMeshInfos();

		const TConstArrayView<FTransformFragment> Transforms = ChunkContext.GetFragmentView<FTransformFragment>();
		const TArrayView<FMassRepresentationFragment> Representations = ChunkContext.GetMutableFragmentView<FMassRepresentationFragment>();
		const TConstArrayView<FMassRepresentationLODFragment> RepresentationLODs = ChunkContext.GetFragmentView<FMassRepresentationLODFragment>();
		const TConstArrayView<FJY_EnemyVisualFragment> Visuals = ChunkContext.GetFragmentView<FJY_EnemyVisualFragment>();

		for (FMassExecutionContext::FEntityIterator EntityIt = ChunkContext.CreateEntityIterator(); EntityIt; ++EntityIt)
		{
			FMassRepresentationFragment& Representation = Representations[EntityIt];
			if (Representation.CurrentRepresentation != EMassRepresentationType::SkinnedMeshInstance)
				continue;

			const FTransform& Transform = Transforms[EntityIt].GetTransform();
			const float LODSignificance = RepresentationLODs[EntityIt].LODSignificance;
			const int32 SkinnedMeshInfoIndex = Representation.SkinnedMeshDescHandle.ToIndex();
			if (ensureMsgf(SkinnedMeshInfos.IsValidIndex(SkinnedMeshInfoIndex), TEXT("Invalid handle index %u for MeshInfos View"), SkinnedMeshInfoIndex) == true)
			{
				FMassInstancedSkinnedMeshInfo& MeshInfo = SkinnedMeshInfos[SkinnedMeshInfoIndex];
				UpdateMeshTransform(ChunkContext.GetEntity(EntityIt), MeshInfo, Transform, Representation.PrevTransform, LODSignificance, Representation.PrevLODSignificance);
				MeshInfo.AddBatchedCustomData(BodyColorByFlags[Visuals[EntityIt].StatusFlags], LODSignificance, Representation.PrevLODSignificance);
			}

			Representation.PrevTransform = Transform;
			Representation.PrevLODSignificance = LODSignificance;
		}
	};
	EntityQuery.ForEachEntityChunk(Context, UpdateMeshes);
}

/* 여러 상태가 걸리면 걸린 상태 색의 평균, 세기는 가장 센 것 — 조합은 256가지뿐이라 처음에 전부 계산해 두고 프레임마다는 표에서 꺼내기만 한다 */
// [OwnClient]
void UJY_MassEnemySkinnedMeshUpdateProcessor::BuildBodyColorTable()
{
	const UJY_StatusEffectData* StatusEffectData = UJY_AssetManager::Get().GetStatusEffectData();
	const int32 StatusCount = FMath::Min(StatusEffectData->StatusEffects.Num(), JY_Mass::MaxStatusCount);

	BodyColorByFlags.SetNum(1 << JY_Mass::MaxStatusCount);
	for (int32 Flags = 0; Flags < BodyColorByFlags.Num(); ++Flags)
	{
		FVector3f ColorSum = FVector3f::ZeroVector;
		float MaxStrength = 0.0f;
		int32 ColorCount = 0;
		for (int32 StatusIndex = 0; StatusIndex < StatusCount; ++StatusIndex)
		{
			if ((Flags & (1 << StatusIndex)) == 0)
				continue;

			const FLinearColor& BodyColor = StatusEffectData->StatusEffects[StatusIndex].MassBodyColor;
			if (BodyColor.A <= 0.0f)
				continue;

			ColorSum += FVector3f(BodyColor.R, BodyColor.G, BodyColor.B);
			MaxStrength = FMath::Max(MaxStrength, BodyColor.A);
			++ColorCount;
		}

		const FVector3f AverageColor = ColorCount > 0 ? ColorSum / ColorCount : FVector3f::OneVector;
		BodyColorByFlags[Flags] = FVector4f(AverageColor.X, AverageColor.Y, AverageColor.Z, MaxStrength);
	}
}
