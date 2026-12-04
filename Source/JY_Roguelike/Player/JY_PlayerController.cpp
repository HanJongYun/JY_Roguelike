#include "Player/JY_PlayerController.h"
#include "Player/JY_PlayerState.h"
#include "Player/JY_CheatManager.h"
#include "Camera/JY_CameraOcclusionFadeComponent.h"
#include "Camera/JY_PlayerCameraManager.h"
#include "AbilitySystem/JY_AbilitySystemComponent.h"
#include "System/JY_GameMode.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "DrawDebugHelpers.h"
#include "InputMappingContext.h"
#include "UI/JY_UIManagerSubsystem.h"
#include "UI/ViewModels/JY_SkillBarViewModel.h"
#include "UI/ViewModels/JY_StatsViewModel.h"
#include "UI/ViewModels/JY_ProgressViewModel.h"
#include "UI/ViewModels/JY_MetaUpgradeViewModel.h"
#include "UI/Screens/JY_BlessingChoiceScreen.h"
#include "Blessing/JY_BlessingChoiceSubsystem.h"
#include "System/JY_AssetManager.h"
#include "System/JY_GameData.h"
#include "System/JY_GameplayTags.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_PlayerController)

AJY_PlayerController::AJY_PlayerController()
{
	CameraOcclusionFadeComponent = CreateDefaultSubobject<UJY_CameraOcclusionFadeComponent>(TEXT("CameraOcclusionFade"));
	CheatClass = UJY_CheatManager::StaticClass();
	PlayerCameraManagerClass = AJY_PlayerCameraManager::StaticClass();
}

/* 서버·혼자 플레이는 BeginPlay 때 PlayerState가 이미 있어 OnRep이 안 온다 → 여기서 연결 */
// [OwnClient] 로컬 컨트롤러만
void AJY_PlayerController::BeginPlay() //override
{
	Super::BeginPlay();

	InitializeLocalUI();
}

/* 클라는 PlayerState가 BeginPlay보다 늦게 복제돼 올 수 있어 도착 시점에 다시 연결 */
// [OwnClient]
void AJY_PlayerController::OnRep_PlayerState() //override
{
	Super::OnRep_PlayerState();

	InitializeLocalUI();
}

/* BeginPlay·OnRep 둘 다 불러도 안전 — Bind 함수들은 먼저 끊고 다시 건다 */
// [OwnClient] 로컬 컨트롤러만
void AJY_PlayerController::InitializeLocalUI()
{
	if (IsLocalPlayerController() == false)
		return;

	UJY_UIManagerSubsystem* UIManager = ULocalPlayer::GetSubsystem<UJY_UIManagerSubsystem>(GetLocalPlayer());
	if (UIManager == nullptr)
		return;

	AJY_PlayerState* JYPlayerState = GetPlayerState<AJY_PlayerState>();
	if (JYPlayerState == nullptr)
		return;

	UJY_StatsViewModel* StatsViewModel = UIManager->GetOrCreateViewModel<UJY_StatsViewModel>();
	StatsViewModel->BindAbilitySystem(JYPlayerState->GetJYAbilitySystemComponent());

	UJY_SkillBarViewModel* SkillBarViewModel = UIManager->GetOrCreateViewModel<UJY_SkillBarViewModel>();
	SkillBarViewModel->BindAbilitySystem(JYPlayerState->GetJYAbilitySystemComponent());

	UJY_ProgressViewModel* ProgressViewModel = UIManager->GetOrCreateViewModel<UJY_ProgressViewModel>();
	ProgressViewModel->BindPlayerState(JYPlayerState);

	UJY_MetaUpgradeViewModel* MetaUpgradeViewModel = UIManager->GetOrCreateViewModel<UJY_MetaUpgradeViewModel>();
	MetaUpgradeViewModel->BindPlayerState(JYPlayerState);
}

/*
 * PlayerState와 캐릭터가 둘 다 복제돼 올 때까지 로딩창 유지 — 하나라도 없으면 빈 HUD·빈 방이 보인다.
 * 부활(폰 교체)을 만들면 이 조건을 다시 본다
 */
// [OwnClient]
bool AJY_PlayerController::ShouldShowLoadingScreen() const //override
{
	return PlayerState == nullptr || GetPawn() == nullptr;
}

/*
 * 클라는 GameMode가 없어 엔진이 CheatManager를 안 만든다 (PlayerController.cpp:1162).
 * 콘솔 명령을 서버로 보낼 쪽이라 만들고, 실행 여부는 서버가 정한다
 */
// [OwnClient]
void AJY_PlayerController::AddCheats(bool bForce) //override
{
	const bool bClient = GetNetMode() == NM_Client;
	Super::AddCheats(bForce == true || bClient == true);
}

// [OwnClient] 로컬 컨트롤러만
/* 로컬 플레이어가 붙은 뒤 호출되어 서브시스템을 확실히 얻는다 */
void AJY_PlayerController::SetupInputComponent() //override
{
	Super::SetupInputComponent();

	if (IsLocalPlayerController() == false)
		return;

	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (Subsystem == nullptr)
		return;

	for (UInputMappingContext* MappingContext : DefaultMappingContexts)
	{
		if (MappingContext != nullptr)
		{
			Subsystem->AddMappingContext(MappingContext, 0);
		}
	}
}

// [OwnClient] 로컬 컨트롤러만 — 입력 바인딩 실행 뒤 엔진이 호출 (PlayerInput.cpp:1310)
void AJY_PlayerController::PostProcessInput(const float DeltaTime, const bool bGamePaused) //override
{
	/* 클라는 PlayerState가 복제로 늦게 올 수 있다 */
	AJY_PlayerState* JYPlayerState = GetPlayerState<AJY_PlayerState>();
	if (JYPlayerState != nullptr)
	{
		UJY_AbilitySystemComponent* JYASC = JYPlayerState->GetJYAbilitySystemComponent();
		JYASC->ProcessAbilityInput(DeltaTime, bGamePaused);
	}

	Super::PostProcessInput(DeltaTime, bGamePaused);
}

/* 값 검증(제단·거리·가격)은 전부 GameMode — PC는 요청을 전달만 한다 */
// [Server]
void AJY_PlayerController::Server_BuyMetaUpgrade_Implementation(FGameplayTag UpgradeTag, AActor* Altar)
{
	AJY_GameMode* GameMode = GetWorld()->GetAuthGameMode<AJY_GameMode>();
	if (GameMode == nullptr)
		return;

	GameMode->TryBuyMetaUpgrade(this, UpgradeTag, Altar);
}

// [Server]
void AJY_PlayerController::Server_RefundAllMetaUpgrades_Implementation(AActor* Altar)
{
	AJY_GameMode* GameMode = GetWorld()->GetAuthGameMode<AJY_GameMode>();
	if (GameMode == nullptr)
		return;

	GameMode->RefundAllMetaUpgrades(this, Altar);
}

/*
 * 엔진 ServerPause는 토글이라 요청이 두 번 오면 반대가 된다 (PlayerController.cpp:1980) — 원하는 상태를 bool로 받는다.
 * 1인 게임이라 클라 요청을 그대로 받는다
 */
// [Server]
void AJY_PlayerController::Server_SetUIPaused_Implementation(bool bPaused)
{
	/* 정지를 건 PC에 해제 조건을 묶어 둔다 — 이 PC가 나가면 엔진이 그 정지를 지운다 */
	SetPause(bPaused, FCanUnpause::CreateUObject(this, &APlayerController::DefaultCanUnpause));
}

// [Server]
void AJY_PlayerController::Server_ChooseBlessing_Implementation(int32 OptionIndex)
{
	UJY_BlessingChoiceSubsystem* BlessingChoice = GetWorld()->GetSubsystem<UJY_BlessingChoiceSubsystem>();
	BlessingChoice->ChooseBlessing(this, OptionIndex);
}

/* 놓쳐도 게임 상태가 틀어지지 않는 일회성 알림 전용 */
// [Server -> Client RPC]
void AJY_PlayerController::Client_ShowNotification_Implementation(EJY_NotificationType Type, const FText& Message)
{
	ULocalPlayer::GetSubsystem<UJY_UIManagerSubsystem>(GetLocalPlayer())->ShowNotification(Type, Message);
}

/* 카드 내용은 서버가 정해 보낸 그대로 보여 주기만 한다. 화면이 켜지기 전에 카드를 넣어 켜질 때 바로 그리게 한다 */
// [Server -> Client RPC]
void AJY_PlayerController::Client_ShowBlessingChoice_Implementation(const TArray<FJY_BlessingChoiceOption>& Options)
{
	const UJY_GameData* GameData = UJY_AssetManager::Get().GetGameData();
	if (ensureMsgf(GameData->BlessingChoiceScreenClass.IsNull() == false, TEXT("DA_JY_GameData에 BlessingChoiceScreenClass가 없음")) == false)
		return;

	TSubclassOf<UJY_ScreenWidget> ScreenClass = GameData->BlessingChoiceScreenClass.LoadSynchronous();

	auto SetOptionsBeforeActivate = [&Options](UJY_ScreenWidget& Screen)
	{
		UJY_BlessingChoiceScreen* BlessingChoiceScreen = CastChecked<UJY_BlessingChoiceScreen>(&Screen);
		BlessingChoiceScreen->SetOptions(Options);
	};
	UJY_UIManagerSubsystem* UIManager = ULocalPlayer::GetSubsystem<UJY_UIManagerSubsystem>(GetLocalPlayer());
	UIManager->PushScreen(JYGameplayTags::UI_Layer_GameMenu, ScreenClass, SetOptionsBeforeActivate);
}

/* [임시코드] (2장 B 끝나면 삭제) 데디 서버 월드에 그린 선은 클라 화면에 안 보여서 선 목록을 받아 내 월드에 그린다 */
// [OwnClient]
void AJY_PlayerController::Client_DrawFlowFieldDebug_Implementation(const TArray<FVector_NetQuantize>& ArrowStarts, const TArray<FVector_NetQuantize>& ArrowEnds, const TArray<FColor>& ArrowColors, const TArray<FVector_NetQuantize>& OutlineStarts, const TArray<FVector_NetQuantize>& OutlineEnds, float Duration)
{
	UWorld* World = GetWorld();
	for (int32 ArrowIndex = 0; ArrowIndex < ArrowStarts.Num(); ++ArrowIndex)
	{
		DrawDebugDirectionalArrow(World, ArrowStarts[ArrowIndex], ArrowEnds[ArrowIndex], 40.0f, ArrowColors[ArrowIndex], false, Duration, 0, 3.0f);
	}

	for (int32 OutlineIndex = 0; OutlineIndex < OutlineStarts.Num(); ++OutlineIndex)
	{
		DrawDebugLine(World, OutlineStarts[OutlineIndex], OutlineEnds[OutlineIndex], FColor::Green, false, Duration, 0, 2.0f);
	}
}
