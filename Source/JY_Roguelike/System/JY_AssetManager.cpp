#include "System/JY_AssetManager.h"
#include "System/JY_GameData.h"
#include "Skill/JY_SkillData.h"
#include "Combat/JY_StatusEffectData.h"
#include "Blessing/JY_BlessingData.h"
#include "Blessing/JY_DuoBlessingData.h"
#include "Blessing/JY_PassiveBlessingData.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_AssetManager)

/* 캐스트 실패 = DefaultEngine.ini AssetManagerClassName 누락 — 원인 모를 오류 대신 여기서 멈춘다 */
UJY_AssetManager& UJY_AssetManager::Get()
{
	check(GEngine != nullptr);

	UJY_AssetManager* AssetManager = Cast<UJY_AssetManager>(GEngine->AssetManager);
	check(AssetManager != nullptr);

	return *AssetManager;
}

/* 작은 에셋을 1회만 로드하므로 동기 로드. 안의 UI 클래스는 Soft라 데디 서버엔 안 올라간다 */
const UJY_GameData* UJY_AssetManager::GetGameData()
{
	if (GameData != nullptr)
		return GameData;

	if (GameDataPath.IsNull() == true)
		return nullptr;

	GameData = GameDataPath.LoadSynchronous();
	if (GameData == nullptr)
		return nullptr;

	return GameData;
}

/* 스킬 GA·스킬 컴포넌트가 매번 쓰는 필수 데이터 — 빠지면 스킬이 하나도 동작하지 않는다 */
const UJY_SkillData* UJY_AssetManager::GetSkillData()
{
	const UJY_GameData* LoadedGameData = GetGameData();
	check(LoadedGameData != nullptr && LoadedGameData->SkillData != nullptr);
	return LoadedGameData->SkillData;
}

/* 상태이상을 거는 공격·함정이 쓰는 필수 데이터 — 빠지면 상태 태그로 수치를 찾을 곳이 없다 */
const UJY_StatusEffectData* UJY_AssetManager::GetStatusEffectData()
{
	const UJY_GameData* LoadedGameData = GetGameData();
	check(LoadedGameData != nullptr && LoadedGameData->StatusEffectData != nullptr);
	return LoadedGameData->StatusEffectData;
}

/* 축복을 하나라도 가진 뒤에만 불린다 — 빠지면 가진 축복의 수치를 찾을 곳이 없다 */
const UJY_BlessingData* UJY_AssetManager::GetBlessingData()
{
	const UJY_GameData* LoadedGameData = GetGameData();
	check(LoadedGameData != nullptr && LoadedGameData->BlessingData != nullptr);
	return LoadedGameData->BlessingData;
}

const UJY_PassiveBlessingData* UJY_AssetManager::GetPassiveBlessingData()
{
	const UJY_GameData* LoadedGameData = GetGameData();
	check(LoadedGameData != nullptr && LoadedGameData->PassiveBlessingData != nullptr);
	return LoadedGameData->PassiveBlessingData;
}

const UJY_DuoBlessingData* UJY_AssetManager::GetDuoBlessingData()
{
	const UJY_GameData* LoadedGameData = GetGameData();
	check(LoadedGameData != nullptr && LoadedGameData->DuoBlessingData != nullptr);
	return LoadedGameData->DuoBlessingData;
}
