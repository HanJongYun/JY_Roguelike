#include "Character/JY_Character.h"
#include "Character/JY_HealthComponent.h"
#include "Interaction/JY_InteractionComponent.h"
#include "Player/JY_PlayerState.h"
#include "AbilitySystem/JY_AbilitySystemComponent.h"
#include "Combat/JY_CombatTypes.h"
#include "Combat/JY_HitReactionComponent.h"
#include "Skill/JY_SkillLoadoutComponent.h"
#include "Blessing/JY_OwnedBlessingComponent.h"
#include "Animation/JY_AfterImageComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Input/JY_InputComponent.h"
#include "System/JY_GameplayTags.h"
#include "InputActionValue.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_Character)

AJY_Character::AJY_Character()
{
	/* 매 프레임 할 일이 없음. 이동은 CMC, 입력은 이벤트로 처리 */
	PrimaryActorTick.bCanEverTick = false;

	/* ini(DefaultInputComponentClass) 대신 폰에서 지정 — APawn::CreatePlayerInputComponent가 이 값을 먼저 쓴다 */
	OverrideInputComponentClass = UJY_InputComponent::StaticClass();

	/* 2단 점프 (판정은 ACharacter::CanJump) */
	JumpMaxCount = 2;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	/* 몸은 컨트롤러 회전을 따르지 않고 이동 방향으로 돈다 */
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* MovementComp = GetCharacterMovement();
	MovementComp->bOrientRotationToMovement = true;
	MovementComp->MaxWalkSpeed = 500.f;
	MovementComp->MinAnalogWalkSpeed = 20.f;

	/* 가속·제동·회전은 Lyra 값. 500cm/s에서 약 33cm에 정지 — 멈춤 애니는 거리 매칭으로 맞춘다 */
	MovementComp->RotationRate = FRotator(0.0f, 720.0f, 0.0f);
	MovementComp->MaxAcceleration = 2400.f;
	MovementComp->GroundFriction = 8.f;
	MovementComp->BrakingDecelerationWalking = 1400.f;
	MovementComp->BrakingFriction = 6.f;
	MovementComp->BrakingFrictionFactor = 1.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);

	/* 절대 회전 — 캐릭터가 돌아도 카메라는 고정 (쿼터뷰) */
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->bUsePawnControlRotation = false;

	/* 충돌 테스트 끔 — 벽 뒤로 가도 카메라가 캐릭터 쪽으로 당겨지지 않게 */
	CameraBoom->bDoCollisionTest = false;

	TopDownCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("TopDownCamera"));
	TopDownCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	TopDownCamera->bUsePawnControlRotation = false;

	HealthComponent = CreateDefaultSubobject<UJY_HealthComponent>(TEXT("HealthComponent"));
	InteractionComponent = CreateDefaultSubobject<UJY_InteractionComponent>(TEXT("InteractionComponent"));
	HitReactionComponent = CreateDefaultSubobject<UJY_HitReactionComponent>(TEXT("HitReactionComponent"));
	SkillLoadoutComponent = CreateDefaultSubobject<UJY_SkillLoadoutComponent>(TEXT("SkillLoadoutComponent"));
	OwnedBlessingComponent = CreateDefaultSubobject<UJY_OwnedBlessingComponent>(TEXT("OwnedBlessingComponent"));
	AfterImageComponent = CreateDefaultSubobject<UJY_AfterImageComponent>(TEXT("AfterImageComponent"));
	HealthComponent->OnDeathStarted.AddDynamic(this, &ThisClass::OnDeathStarted);

	/* 외형 전용 — 판정은 따로 한다 */
	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(GetMesh(), WeaponSocketName);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	/* 연출용이라 복제 없음 — 각 클라가 자기 화면에서만 그린다 */
	CharacterLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CharacterLight"));
	CharacterLight->SetupAttachment(RootComponent);
	CharacterLight->SetRelativeLocation(FVector(0.0f, 0.0f, 150.0f));
	CharacterLight->SetIntensityUnits(ELightUnits::Candelas);
	CharacterLight->SetIntensity(10.0f);
	CharacterLight->SetAttenuationRadius(400.0f);
	CharacterLight->SetLightColor(FLinearColor(1.0f, 0.85f, 0.7f));

	/* 그림자 끔 — 동적 그림자 비용 절감, 캐릭터 자체 그림자와 겹치지 않게 */
	CharacterLight->SetCastShadows(false);
}

/* BP에서 바꾼 카메라 수치를 붐에 적용. 절대 회전이라 SetRelativeRotation = 월드 회전 */
void AJY_Character::OnConstruction(const FTransform& Transform) //override
{
	Super::OnConstruction(Transform);

	CameraBoom->SetRelativeRotation(CameraBoomRotation);
	CameraBoom->TargetArmLength = CameraBoomLength;

	/* BP에서 소켓 이름을 바꿨을 수 있어 다시 붙인다 */
	WeaponMesh->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, WeaponSocketName);
}

// [Server]
/* 서버는 빙의 시점에 PlayerState가 확실히 있다 */
void AJY_Character::PossessedBy(AController* NewController) //override
{
	Super::PossessedBy(NewController);

	InitializeAbilitySystem();

	if (ensureMsgf(AbilitySet != nullptr, TEXT("%s에 AbilitySet이 없음"), *GetNameSafe(this)) == false)
		return;

	UJY_AbilitySystemComponent* JYASC = GetJYAbilitySystemComponent();
	if (JYASC == nullptr)
		return;

	AbilitySet->GiveToAbilitySystem(JYASC, OUT GrantedAbilityHandles, this);
	SkillLoadoutComponent->GiveStartSkills(JYASC);
}

// [Server]
/* 같은 PlayerState로 다시 빙의하면 이중 지급되므로 지급한 것을 회수. Super가 PlayerState를 비우므로(APawn::UnPossessed) 먼저 */
void AJY_Character::UnPossessed() //override
{
	UJY_AbilitySystemComponent* JYASC = GetJYAbilitySystemComponent();
	if (JYASC != nullptr)
	{
		GrantedAbilityHandles.TakeFromAbilitySystem(JYASC);
		SkillLoadoutComponent->RemoveAllSkills(JYASC);
	}

	Super::UnPossessed();
}

UJY_AbilitySystemComponent* AJY_Character::GetJYAbilitySystemComponent() const
{
	const AJY_PlayerState* JYPlayerState = GetPlayerState<AJY_PlayerState>();
	if (JYPlayerState == nullptr)
		return nullptr;

	return JYPlayerState->GetJYAbilitySystemComponent();
}

// [OwnClient] [SimulatedProxy]
/* 클라는 PlayerState가 복제로 늦게 올 수 있어 도착 시점에 연결 */
void AJY_Character::OnRep_PlayerState() //override
{
	Super::OnRep_PlayerState();

	InitializeAbilitySystem();
}

/* 소유자 = PlayerState(ASC 주인), 아바타 = 이 캐릭터. 폰이 바뀌면 아바타만 갈아끼운다 */
void AJY_Character::InitializeAbilitySystem()
{
	AJY_PlayerState* JYPlayerState = GetPlayerState<AJY_PlayerState>();
	if (JYPlayerState == nullptr)
		return;

	UJY_AbilitySystemComponent* JYASC = JYPlayerState->GetJYAbilitySystemComponent();
	check(JYASC);

	JYASC->InitAbilityActorInfo(JYPlayerState, this);
	HealthComponent->InitializeWithAbilitySystem(JYASC);

#if !UE_BUILD_SHIPPING
	/* [임시] 사망 후 로비 복귀가 생기기 전까지 플레이어는 안 죽는다 (끄기: JYUnlimitedHealth 0) */
	/* 체력 판정은 서버만 하므로 서버 ASC에만. 다시 불려도 1개로 맞춘다 */
	if (HasAuthority() == true)
	{
		JYASC->SetLooseGameplayTagCount(JYGameplayTags::Cheat_UnlimitedHealth, 1);
	}
#endif
}

void AJY_Character::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) //override
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	/* [임시] 입력 에셋 없이 키 직접 바인딩. 정식화 때 InputConfig 태그로 옮긴다 */
	PlayerInputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &ThisClass::ZoomCamera);
	PlayerInputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &ThisClass::ZoomCamera);

	if (ensureMsgf(InputConfig != nullptr, TEXT("%s에 InputConfig가 없음"), *GetNameSafe(this)) == false)
		return;

	/* 생성자 OverrideInputComponentClass로 정한 클래스 */
	UJY_InputComponent* JYInputComponent = CastChecked<UJY_InputComponent>(PlayerInputComponent);
	JYInputComponent->BindNativeAction(InputConfig, JYGameplayTags::InputTag_Move, ETriggerEvent::Triggered, this, &ThisClass::Move);
	JYInputComponent->BindNativeAction(InputConfig, JYGameplayTags::InputTag_Interact, ETriggerEvent::Started, this, &ThisClass::Interact);
	JYInputComponent->BindAbilityActions(InputConfig, this, &ThisClass::Input_AbilityInputTagPressed, &ThisClass::Input_AbilityInputTagReleased);
}

// [OwnClient] [임시] 카메라는 로컬 연출이라 복제 없음
void AJY_Character::ZoomCamera(FKey Key)
{
	const float Direction = (Key == EKeys::MouseScrollUp) ? -1.0f : 1.0f;
	CameraBoom->TargetArmLength = FMath::Clamp(CameraBoom->TargetArmLength + Direction * CameraZoomStep, CameraZoomMin, CameraZoomMax);
}

// [OwnClient]
void AJY_Character::Input_AbilityInputTagPressed(FGameplayTag InputTag)
{
	UJY_AbilitySystemComponent* JYASC = GetJYAbilitySystemComponent();
	if (JYASC == nullptr)
		return;

	JYASC->AbilityInputTagPressed(InputTag);
}

// [OwnClient]
void AJY_Character::Input_AbilityInputTagReleased(FGameplayTag InputTag)
{
	UJY_AbilitySystemComponent* JYASC = GetJYAbilitySystemComponent();
	if (JYASC == nullptr)
		return;

	JYASC->AbilityInputTagReleased(InputTag);
}

// [Server] [SimulatedProxy]
/* 끄면 남의 화면 가속도가 속도 방향 단위벡터라 멈춤 시작을 애님이 알 수 없다 */
bool AJY_Character::ShouldReplicateAcceleration() const //override
{
	return true;
}

// [OwnClient] 로컬 입력 → CMC가 예측 이동, 서버가 검증
/* 카메라 붐 Yaw 기준으로 방향을 잡아 W가 항상 화면 위가 되게 한다 */
void AJY_Character::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();

	const FRotator YawRotation(0.0f, CameraBoom->GetComponentRotation().Yaw, 0.0f);
	const FVector ForwardDir = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDir = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDir, MovementVector.Y);
	AddMovementInput(RightDir, MovementVector.X);
}

// [OwnClient] 로컬 입력 → 초점 대상 사용 (메뉴가 열려 있으면 게임 입력이 막혀 오지 않음)
void AJY_Character::Interact()
{
	InteractionComponent->Interact();
}

// [Server] [OwnClient] [SimulatedProxy] — HealthComponent가 모두에서 방송
void AJY_Character::OnDeathStarted(AActor* OwningActor)
{
	DisableMovementAndCollision();
}

void AJY_Character::DisableMovementAndCollision()
{
	if (GetController() != nullptr)
	{
		GetController()->SetIgnoreMoveInput(true);
	}

	UCapsuleComponent* CapsuleComp = GetCapsuleComponent();
	check(CapsuleComp);
	CapsuleComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CapsuleComp->SetCollisionResponseToAllChannels(ECR_Ignore);

	UCharacterMovementComponent* MovementComp = GetCharacterMovement();
	MovementComp->StopMovementImmediately();
	MovementComp->DisableMovement();
}

/* ASC가 PlayerState에 있어 이 인터페이스가 없으면 노티파이·판정이 캐릭터에서 ASC를 못 찾는다 (AbilitySystemGlobals.cpp:239) */
UAbilitySystemComponent* AJY_Character::GetAbilitySystemComponent() const //override
{
	return GetJYAbilitySystemComponent();
}

FGenericTeamId AJY_Character::GetGenericTeamId() const //override
{
	return FGenericTeamId(static_cast<uint8>(EJY_Team::Player));
}
