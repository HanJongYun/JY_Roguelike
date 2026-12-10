#include "Toolsets/JY_LevelToolset.h"

#include "Editor.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "EditorLevelUtils.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/World.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "NavMesh/RecastNavMesh.h"
#include "Engine/Blueprint.h"
#include "FileHelpers.h"
#include "UObject/UObjectHash.h"

FString UJY_LevelToolset::AddStreamingLevel(const FString& LevelPackageName, const FVector& Location)
{
	UWorld* World = GEditor->GetEditorWorldContext().World();

	/* AlwaysLoaded면 방이 한꺼번에 떠서 방 하나씩 불러오기와 어긋난다 */
	const FTransform LevelTransform(Location);
	ULevelStreaming* AddedLevel = UEditorLevelUtils::AddLevelToWorld(World, *LevelPackageName, ULevelStreamingDynamic::StaticClass(), LevelTransform);
	if (AddedLevel == nullptr)
		return FString();

	/* 엔진이 추가한 방을 현재 레벨로 바꾼다 — 이후 배치 액터가 방 맵에 들어가지 않게 되돌림 (EditorLevelUtils.cpp:412) */
	World->SetCurrentLevel(World->PersistentLevel);

	return AddedLevel->GetWorldAssetPackageName();
}

TArray<FString> UJY_LevelToolset::GetStreamingLevels()
{
	UWorld* World = GEditor->GetEditorWorldContext().World();

	TArray<FString> Lines;
	for (const ULevelStreaming* StreamingLevel : World->GetStreamingLevels())
	{
		/* 엔진도 목록 안 null을 건너뜀 (LevelStreaming.cpp:287) */
		if (StreamingLevel == nullptr)
			continue;

		const FVector Location = StreamingLevel->LevelTransform.GetLocation();
		const FString ClassName = StreamingLevel->GetClass()->GetName();
		Lines.Add(FString::Printf(TEXT("%s %s %s"), *StreamingLevel->GetWorldAssetPackageName(), *Location.ToString(), *ClassName));
	}

	return Lines;
}

int32 UJY_LevelToolset::BuildNavigation()
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	UNavigationSystemV1* NavigationSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	NavigationSystem->Build();

	/* 네비 볼륨이 없는 맵이면 네비 데이터 자체가 안 생김 */
	const ARecastNavMesh* NavMesh = Cast<ARecastNavMesh>(NavigationSystem->GetDefaultNavDataInstance());
	if (NavMesh == nullptr)
		return 0;

	return NavMesh->GetNavMeshTilesCount();
}

bool UJY_LevelToolset::IsNavigationBuilding()
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	UNavigationSystemV1* NavigationSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	return NavigationSystem->IsNavigationBuildInProgress();
}

TArray<FString> UJY_LevelToolset::CheckNavPaths(int32 PIEInstance, const FVector& Start, const TArray<FVector>& Ends)
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	if (PIEInstance >= 0)
	{
		const FWorldContext* PIEWorldContext = GEditor->GetPIEWorldContext(PIEInstance);
		if (PIEWorldContext == nullptr)
			return { TEXT("PIE 월드 없음") };

		World = PIEWorldContext->World();
	}

	TArray<FString> Lines;
	for (const FVector& End : Ends)
	{
		const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World, Start, End);
		if (Path == nullptr || Path->IsValid() == false)
		{
			Lines.Add(TEXT("NONE"));
			continue;
		}

		const TCHAR* Result = Path->IsPartial() ? TEXT("PARTIAL") : TEXT("OK");
		Lines.Add(FString::Printf(TEXT("%s %.0f"), Result, Path->GetPathLength()));
	}

	return Lines;
}

FString UJY_LevelToolset::RunPIEConsoleCommand(int32 PIEInstance, const FString& Command)
{
	for (const FWorldContext& WorldContext : GEngine->GetWorldContexts())
	{
		if (WorldContext.WorldType != EWorldType::PIE || WorldContext.PIEInstance != PIEInstance)
			continue;

		/* 데디 서버 월드엔 로컬 플레이어가 없다 — 그땐 월드에 직접 (servertravel 등 서버 명령) */
		const TWeakObjectPtr<UWorld> WeakWorld = WorldContext.World();
		auto RunCommand = [WeakWorld, Command](float DeltaSeconds)
		{
			UWorld* TargetWorld = WeakWorld.Get();
			if (TargetWorld == nullptr)
				return false;

			APlayerController* PlayerController = TargetWorld->GetFirstPlayerController();
			if (PlayerController != nullptr)
			{
				PlayerController->ConsoleCommand(Command);
			}
			else
			{
				GEngine->Exec(TargetWorld, *Command);
			}

			/* 한 번만 */
			return false;
		};
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(RunCommand));
		return TEXT("Scheduled");
	}

	return TEXT("No PIE world with that instance");
}

TArray<FString> UJY_LevelToolset::FixBlueprintSubobjectFlags(const FString& BlueprintPath)
{
	TArray<FString> Fixed;

	const UBlueprint* Blueprint = LoadObject<UBlueprint>(nullptr, *BlueprintPath);
	if (Blueprint == nullptr || Blueprint->GeneratedClass == nullptr)
	{
		Fixed.Add(TEXT("NotFound"));
		return Fixed;
	}

	UObject* DefaultObject = Blueprint->GeneratedClass->GetDefaultObject();
	TArray<UObject*> Subobjects;
	GetObjectsWithOuter(DefaultObject, OUT Subobjects, true);

	/* 원본이 다른 파일(맵)에서 참조되려면 Public, 사본의 원본 역할을 하려면 ArchetypeObject가 있어야 한다 */
	const EObjectFlags RequiredFlags = RF_Public | RF_ArchetypeObject;
	for (UObject* Subobject : Subobjects)
	{
		if (Subobject->HasAllFlags(RequiredFlags) == true)
		{
			continue;
		}

		Fixed.Add(FString::Printf(TEXT("%s 0x%08x"), *Subobject->GetName(), static_cast<uint32>(Subobject->GetFlags())));
		Subobject->SetFlags(RequiredFlags);
	}

	if (Fixed.Num() > 0)
	{
		UPackage* Package = Blueprint->GetPackage();
		Package->MarkPackageDirty();
		UEditorLoadingAndSavingUtils::SavePackages({ Package }, false);
	}

	return Fixed;
}
