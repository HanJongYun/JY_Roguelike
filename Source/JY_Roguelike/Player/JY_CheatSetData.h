#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "JY_CheatSetData.generated.h"

/* 치트 묶음 1개 — 이름 하나로 콘솔 명령 여러 개를 차례로 실행한다 */
USTRUCT(BlueprintType)
struct FJY_CheatSetEntry
{
	GENERATED_BODY()

	/* JYCheatSet 뒤에 적는 이름 (예: Blessing) */
	UPROPERTY(EditDefaultsOnly)
	FName SetName;

	/* 위에서부터 실행할 콘솔 명령 (예: JYGiveBlessing Fire BasicAttack) */
	UPROPERTY(EditDefaultsOnly)
	TArray<FString> Commands;
};

/* 모든 치트 묶음 (DA_JY_CheatSetData) */
UCLASS(BlueprintType, Const)
class UJY_CheatSetData : public UDataAsset
{
	GENERATED_BODY()

public:
	/* 이름으로 치트 묶음 찾기. 없으면 nullptr */
	const FJY_CheatSetEntry* FindCheatSet(FName SetName) const;

public:
	/* 설정값 — DA_JY_CheatSetData */

	/* 치트 묶음 목록 */
	UPROPERTY(EditDefaultsOnly, Category = "Cheat", Meta = (TitleProperty = "SetName"))
	TArray<FJY_CheatSetEntry> CheatSets;
};
