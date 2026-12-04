#include "Animation/JY_AfterImageComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInterface.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_AfterImageComponent)

/* 잔상이 있을 때만 돈다 — 시간 멈춤 중에도 주인 시간을 따라 실제 시간으로 사라진다 */
UJY_AfterImageComponent::UJY_AfterImageComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

// [OwnClient] [SimulatedProxy]
void UJY_AfterImageComponent::StartAfterImage(UMaterialInterface* Material, float Interval, float Lifetime)
{
	if (AfterImagePool.IsEmpty() == true)
	{
		CreatePool();
	}

	AfterImageMaterial = Material;
	SpawnInterval = Interval;
	AfterImageSeconds = Lifetime;
	SecondsToNextSpawn = 0.0f;
	bSpawning = true;
	SetComponentTickEnabled(true);
}

// [OwnClient] [SimulatedProxy]
void UJY_AfterImageComponent::StopAfterImage()
{
	bSpawning = false;
}

// [OwnClient] [SimulatedProxy]
/* 캐릭터에 붙이지 않는다 — 몸이 움직여도 잔상은 남긴 자리에 있다 */
void UJY_AfterImageComponent::CreatePool()
{
	const ACharacter* OwnerCharacter = CastChecked<ACharacter>(GetOwner());
	const USkeletalMeshComponent* OwnerMesh = OwnerCharacter->GetMesh();
	AfterImagePool.Reserve(PoolSize);
	SecondsLeft.Init(0.0f, PoolSize);
	for (int32 PoolIndex = 0; PoolIndex < PoolSize; ++PoolIndex)
	{
		UPoseableMeshComponent* AfterImage = NewObject<UPoseableMeshComponent>(GetOwner());
		AfterImage->SetSkinnedAssetAndUpdate(OwnerMesh->GetSkeletalMeshAsset());
		AfterImage->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		AfterImage->SetCastShadow(false);
		AfterImage->SetVisibility(false);
		AfterImage->RegisterComponent();
		AfterImagePool.Add(AfterImage);
	}
}

// [OwnClient] [SimulatedProxy]
/* 가장 오래된 것부터 다시 쓴다 — 묶음보다 많이 남기면 오래된 잔상이 일찍 사라진다 */
void UJY_AfterImageComponent::ShowAfterImage()
{
	const ACharacter* OwnerCharacter = CastChecked<ACharacter>(GetOwner());
	USkeletalMeshComponent* OwnerMesh = OwnerCharacter->GetMesh();
	UPoseableMeshComponent* AfterImage = AfterImagePool[NextPoolIndex];
	AfterImage->SetWorldTransform(OwnerMesh->GetComponentTransform());
	AfterImage->CopyPoseFromSkeletalComponent(OwnerMesh);

	const int32 MaterialCount = AfterImage->GetNumMaterials();
	for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
	{
		AfterImage->SetMaterial(MaterialIndex, AfterImageMaterial);
	}

	AfterImage->SetVisibility(true);
	SecondsLeft[NextPoolIndex] = AfterImageSeconds;
	NextPoolIndex = (NextPoolIndex + 1) % AfterImagePool.Num();
}

// [OwnClient] [SimulatedProxy]
void UJY_AfterImageComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) //override
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bSpawning == true)
	{
		SecondsToNextSpawn -= DeltaTime;
		if (SecondsToNextSpawn <= 0.0f)
		{
			ShowAfterImage();
			SecondsToNextSpawn += SpawnInterval;
		}
	}

	bool bAnyVisible = false;
	for (int32 PoolIndex = 0; PoolIndex < AfterImagePool.Num(); ++PoolIndex)
	{
		if (SecondsLeft[PoolIndex] <= 0.0f)
			continue;

		SecondsLeft[PoolIndex] -= DeltaTime;
		if (SecondsLeft[PoolIndex] <= 0.0f)
		{
			AfterImagePool[PoolIndex]->SetVisibility(false);
			continue;
		}
		bAnyVisible = true;
	}

	if (bSpawning == false && bAnyVisible == false)
	{
		SetComponentTickEnabled(false);
	}
}
