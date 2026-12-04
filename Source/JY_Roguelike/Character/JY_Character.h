#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "AbilitySystemInterface.h"
#include "GenericTeamAgentInterface.h"
#include "AbilitySystem/JY_AbilitySet.h"
#include "JY_Character.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UJY_InputConfig;
class UJY_AbilitySystemComponent;
class UJY_HealthComponent;
class UJY_InteractionComponent;
class UJY_HitReactionComponent;
class UJY_SkillLoadoutComponent;
class UJY_OwnedBlessingComponent;
class UJY_AfterImageComponent;
struct FInputActionValue;

/* 쿼터뷰 카메라로 움직이는 플레이어 캐릭터 */
UCLASS()
class AJY_Character : public ACharacter, public IAbilitySystemInterface, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

public:
	AJY_Character();

public:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;
	virtual void UnPossessed() override;

	//~IAbilitySystemInterface — PlayerState의 ASC (LyraCharacter와 같음)
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	//~IGenericTeamAgentInterface
	virtual FGenericTeamId GetGenericTeamId() const override;

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual bool ShouldReplicateAcceleration() const override;

public:
	/* PlayerState의 ASC (아직 없으면 nullptr) */
	UJY_AbilitySystemComponent* GetJYAbilitySystemComponent() const;

protected:
	void Move(const FInputActionValue& Value);

	void Interact();

	/* 어빌리티 입력 눌림 → ASC */
	void Input_AbilityInputTagPressed(FGameplayTag InputTag);

	/* 어빌리티 입력 뗌 → ASC */
	void Input_AbilityInputTagReleased(FGameplayTag InputTag);

	/* PlayerState의 ASC에 이 캐릭터를 아바타로 연결 */
	void InitializeAbilitySystem();

	/* 죽기 시작하면 이동·충돌 끄기 */
	UFUNCTION()
	void OnDeathStarted(AActor* OwningActor);

	/* 이동 입력·이동·캡슐 충돌 정지 */
	void DisableMovementAndCollision();

	/* [임시] 마우스 휠로 카메라 거리 조절. 휠 위 = 가까이, 휠 아래 = 멀리 */
	void ZoomCamera(FKey Key);

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "JY|Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "JY|Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> TopDownCamera;

	/* 체력 0 → 죽음 상태 복제 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "JY|Health", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UJY_HealthComponent> HealthComponent;

	/* 가까운 상호작용 대상 고르기 + E 처리 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "JY|Interaction", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UJY_InteractionComponent> InteractionComponent;

	/* 피격 반응 — 몽타주·번쩍임은 BP_JY_Character 컴포넌트 디테일에서 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "JY|Health", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UJY_HitReactionComponent> HitReactionComponent;

	/* 스킬 슬롯 — 빙의 때 DA_JY_SkillData대로 지급, 해제 때 회수 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "JY|Skill", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UJY_SkillLoadoutComponent> SkillLoadoutComponent;

	/* 가진 축복 — 타격 때 그 행동의 속성·상태이상·피해 증가를 채운다 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "JY|Blessing", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UJY_OwnedBlessingComponent> OwnedBlessingComponent;

	/* 돌진 잔상 — 몽타주의 JY After Image 노티파이 구간이 켠다 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "JY|Animation", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UJY_AfterImageComponent> AfterImageComponent;

	/* 손에 든 무기 외형. 메시 에셋은 BP_JY_Character에서 지정 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "JY|Weapon", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	/* 어두운 맵에서 캐릭터 주변을 밝히는 조명 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "JY|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPointLightComponent> CharacterLight;

private:
	/* 설정값 — BP_JY_Character의 Class Defaults에서 수정 */

	/* 카메라 붐의 월드 기준 회전 (캐릭터가 돌아도 고정) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Camera")
	FRotator CameraBoomRotation = FRotator(-55.0f, 0.0f, 0.0f);

	/* 캐릭터와 카메라 사이 거리 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Camera")
	float CameraBoomLength = 1300.0f;

	/* [임시] 휠 한 칸당 카메라 거리 변화량 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Camera")
	float CameraZoomStep = 100.0f;

	/* [임시] 휠 줌 최소·최대 거리 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Camera")
	float CameraZoomMin = 400.0f;

	UPROPERTY(EditDefaultsOnly, Category = "JY|Camera")
	float CameraZoomMax = 3000.0f;

	/* 무기를 붙일 캐릭터 메시 소켓 (weapon_r 뼈) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Weapon")
	FName WeaponSocketName = TEXT("weapon_rSocket");

	/* 키와 입력 태그 목록 (이동·상호작용·점프·대시) */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Input")
	TObjectPtr<UJY_InputConfig> InputConfig;

	/* 빙의 때 서버가 지급하는 어빌리티 묶음 */
	UPROPERTY(EditDefaultsOnly, Category = "JY|Ability")
	TObjectPtr<UJY_AbilitySet> AbilitySet;

private:
	/* 지급한 어빌리티 핸들. 빙의 해제 때 회수 */
	FJY_AbilitySet_GrantedHandles GrantedAbilityHandles;
};
