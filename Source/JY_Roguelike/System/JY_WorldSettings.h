#pragma once

#include "CoreMinimal.h"
#include "GameFramework/WorldSettings.h"
#include "JY_WorldSettings.generated.h"

class UJY_RegionData;
class AJY_RoomEnemySpawnPoint;

/* 전투 방의 웨이브 하나 — 무엇이 몇 마리 나올지는 각 스폰 지점이 정한다 */
USTRUCT()
struct FJY_RoomWave
{
	GENERATED_BODY()

	/* 이 웨이브에 적을 내는 지점 — 같은 방 맵에 놓은 것만. 한 지점을 여러 웨이브에 넣어도 된다 */
	UPROPERTY(EditAnywhere, Category = "JY|Wave")
	TArray<TObjectPtr<AJY_RoomEnemySpawnPoint>> SpawnPoints;

	/* 살아 있는 적이 이 수 이하가 되면 다음 웨이브가 나온다 (0 = 전멸). 마지막 웨이브는 무시하고 전멸해야 클리어 */
	UPROPERTY(EditAnywhere, Category = "JY|Wave", Meta = (ClampMin = "0"))
	int32 NextWaveAliveEnemyCount = 0;
};

/* 맵마다 다른 설정을 담는 곳 — 에디터 World Settings 패널에서 맵별로 수정 */
UCLASS()
class AJY_WorldSettings : public AWorldSettings
{
	GENERATED_BODY()

public:
	AJY_WorldSettings(const FObjectInitializer& ObjectInitializer);

public:
	bool ShouldShowHUD() const { return bShowHUD; }

	bool ShouldShowCombatHUD() const { return bShowCombatHUD; }

	const FText& GetAreaNameText() const { return AreaNameText; }

	const UJY_RegionData* GetRegionData() const { return RegionData; }

	const TArray<FJY_RoomWave>& GetWaves() const { return Waves; }

private:
	/* 설정값 — World Settings 패널 > JY에서 수정 (Waves 말고는 퍼시스턴트 맵 것만 쓰임) */

	/* HUD(체력·영혼석·안내)를 올림 (타이틀 false) */
	UPROPERTY(EditAnywhere, Category = "JY|UI")
	bool bShowHUD = true;

	/* 체력 구슬 등 전투 표시를 보임 (로비 false) */
	UPROPERTY(EditAnywhere, Category = "JY|UI")
	bool bShowCombatHUD = true;

	/* 도착하면 위쪽 배너에 띄울 지역 이름 (예: 영혼의 성소). 비우면 안 띄움 */
	UPROPERTY(EditAnywhere, Category = "JY|UI")
	FText AreaNameText;

	/* 던전 지역 맵의 방 순서 데이터 (DA_JY_Region01). 비우면 방 진행이 꺼진다 */
	UPROPERTY(EditAnywhere, Category = "JY|Room")
	TObjectPtr<const UJY_RegionData> RegionData;

	/* 전투 방 맵의 웨이브 순서 — 방 맵을 단독으로 열어 수정한다. 지역·로비 맵은 비워 둔다 (방 맵 것은 서버가 방 레벨에서 직접 읽는다) */
	UPROPERTY(EditAnywhere, Category = "JY|Wave")
	TArray<FJY_RoomWave> Waves;
};
