#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CheatManager.h"
#include "JY_CheatManager.generated.h"

class AJY_PlayerState;
class UJY_OwnedBlessingComponent;

/* 시험용 콘솔 명령 (치트가 허용된 서버만) */
UCLASS(Within = PlayerController)
class UJY_CheatManager : public UCheatManager
{
	GENERATED_BODY()

public:
	/* 내 체력 깎기 (예: JYDamage 10) */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYDamage(float Amount);

	/* 내 체력 채우기 (예: JYHeal 10) */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYHeal(float Amount);

	/* 행동 축복 얻기 — 계열·행동 태그의 끝 이름 (예: JYGiveBlessing Fire BasicAttack = Element.Fire, Skill.BasicAttack) */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYGiveBlessing(const FString& ElementName, const FString& ActionName);

	/* 패시브 축복 얻기 — 계열 태그의 끝 이름 (예: JYGivePassive Fire). 그 계열 행동 축복이 있어야 한다 */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYGivePassive(const FString& ElementName);

	/* Duo 축복 얻기 — Blessing.Duo 태그의 끝 이름 (예: JYGiveDuo FireFrost). 두 계열 행동 축복이 있어야 한다 */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYGiveDuo(const FString& DuoName);

	/* 축복 3택1 띄우기 — 계열 태그의 끝 이름 (예: JYOfferBlessing Fire). 그 계열 카드를 뽑아 내 화면에 띄운다 */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYOfferBlessing(const FString& ElementName);

	/* 치트 묶음 실행 — DA_JY_CheatSetData에 적힌 명령을 차례로 (예: JYCheatSet Blessing). 내 쪽에서 실행해 서버·클라 치트를 다 넣을 수 있다 */
	UFUNCTION(Exec)
	void JYCheatSet(FName SetName);

	/* 영혼석 더하기 (예: JYAddSoul 100) */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYAddSoul(int32 Amount);

	/* 쿨타임 무시 켜기·끄기 (예: JYNoCooldown 1) — 내 쪽과 서버 양쪽에 켠다 */
	UFUNCTION(Exec)
	void JYNoCooldown(bool bEnable);

	/* 지금 방을 깬 것으로 처리 — 보상이 나타나고, 받으면 출구 문이 열린다 */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYClearRoom();

	/* 내 주변 부서지는 물체를 모두 부수기 (예: JYBreakProps 500) */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYBreakProps(float Radius);

	/* 내 캐릭터가 맞은 것처럼 피격 반응 보기 (예: JYHitReact F Spike) — 방향 F·B·L·R = 때린 쪽, 이름 = GameplayCue.Hit 끝 이름(비우면 Spike) */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYHitReact(const FString& Direction, const FString& CueName);

	/* 피해 범위 보이기 켜기·끄기 — 내 공격 판정(jy.Combat.DrawHitShapes)·함정 범위(jy.Debug.ShowRanges) */
	UFUNCTION(Exec)
	void JYShowRanges();

	/* 안 죽기 켜기·끄기 (예: JYUnlimitedHealth 0) — 기본 켜짐 */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYUnlimitedHealth(bool bEnable);

	/* 지금 방의 적 스폰 지점마다 Mass 적을 둘레에 만들기 (예: JYMassSpawn 3) */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYMassSpawn(int32 CountPerPoint);

	/* [임시코드] 적을 전부 지우고 내 앞 7m에 N마리만 만들기 (예: ServerExec "JYMassSpawnFront 1") — 2.5에서 삭제 */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYMassSpawnFront(int32 Count);

	/* 내 둘레 4m에 구슬 N개 만들기 (예: JYSpawnOrb 0 8 — 레벨 0 = 일반, 1 = 엘리트) */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYSpawnOrb(int32 OrbLevel, int32 Count);

	/* Mass 적 전부를 X로 옮기기 — 클라에 따라오는지 보기 (예: JYMassMove 300) */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYMassMove(float Distance);

	/* Mass 적 전부의 체력 깎기 — 클라 머리 위 숫자가 바뀌는지 보기 (예: JYMassDamageAll 10) */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYMassDamageAll(float Damage);

	/* 내 주변 반경 안의 Mass 적을 바깥으로 날리기 — 힘 ÷ 적 질량 = 속도 (예: ServerExec "JYMassKnockback 500 40000 30000" = 반경 5m, 미는 힘, 띄우는 힘) */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYMassKnockback(float Radius, float HorizontalImpulse, float VerticalImpulse);

	/* [임시코드] 플로우 필드 보이기 켜기·끄기 — 다각형 테두리(초록)·문 방향(노랑), 적마다 갈 곳(빨강) (예: ServerExec "JYShowFlowField 1") — 2장 B 끝나면 삭제 */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void JYShowFlowField(bool bEnable);

	/* 테스트 — 입력 태그 하나를 눌렀다 뗌 (예: JYPressInput InputTag.Attack 0.3 → 좌클릭, 0.3초 뒤 화면 저장) */
	UFUNCTION(Exec)
	void JYPressInput(FName InputTagName, float ShotDelaySeconds);

private:
	/* [임시코드] 플로우 필드 선을 모아 내 클라로 보낸다 — 2장 B 끝나면 삭제 */
	void SendFlowFieldDebugLines();

	/* 음수=데미지, 양수=회복 */
	void ApplyHealthDelta(float Delta);

	AJY_PlayerState* GetJYPlayerState() const;

	/* 내 캐릭터의 가진 축복. 캐릭터가 아직 없으면 nullptr */
	UJY_OwnedBlessingComponent* GetOwnedBlessingComponent() const;

private:
	/* [임시코드] JYShowFlowField 반복 전송 — 2장 B 끝나면 삭제 */
	FTimerHandle FlowFieldDebugTimerHandle;
};
