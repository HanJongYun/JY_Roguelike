#include "Orb/JY_Orb.h"

#include "Orb/JY_OrbData.h"
#include "AbilitySystem/JY_AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Mass/Core/JY_EnemyDefinition.h"
#include "System/JY_AssetManager.h"
#include "System/JY_GameData.h"
#include "System/JY_GameMode.h"
#include "Components/SphereComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_Orb)

namespace JY_Orb
{
	/* 구슬 이펙트(NS_JY_Orb)·흡수 이펙트(NS_JY_OrbAbsorbRing)에 만들어 둔 사용자 변수 이름 */
	const FName ColorParameterName(TEXT("User.Color"));
	const FName DarkColorParameterName(TEXT("User.DarkColor"));

	/* 구슬 안쪽 어두운 색 = 구슬 색 × 이 값 — 팩 재질 MI_Orb_1_red의 Color 1 ÷ Color 2 비율 */
	constexpr float DarkColorScale = 0.125f;

	/* FJY_OrbLevel::CooldownReductionRate는 만분율 */
	constexpr float RateDenominator = 10000.0f;

	const UJY_OrbData& GetOrbData()
	{
		const UJY_GameData* GameData = UJY_AssetManager::Get().GetGameData();
		check(GameData->OrbData != nullptr);
		return *GameData->OrbData;
	}
}

AJY_Orb::AJY_Orb()
{
	bReplicates = true;

	/* 클라에서 날아오는 동안만 Tick을 켠다 — 바닥에 있을 때·서버는 돌 일이 없다 */
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	/* 반경은 SpawnOrb가 데이터 값으로 넣는다 */
	SphereComponent = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComponent"));
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SphereComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	SphereComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	RootComponent = SphereComponent;

	/* 데디 서버는 그리지 않아서 클라 BeginPlay에서만 켠다 */
	NiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("NiagaraComponent"));
	NiagaraComponent->SetupAttachment(SphereComponent);
	NiagaraComponent->bAutoActivate = false;
}

void AJY_Orb::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const //override
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AJY_Orb, Level);
	DOREPLIFETIME(AJY_Orb, AttractServerTime);
	DOREPLIFETIME(AJY_Orb, FlightSeconds);
}

/* 복제로 생긴 Actor는 첫 값을 다 받은 뒤 BeginPlay가 불린다 (DataChannel.cpp:3537 PostNetInit) */
// [Server] [OwnClient]
void AJY_Orb::BeginPlay() //override
{
	Super::BeginPlay();

	if (GetNetMode() == NM_DedicatedServer)
		return;

	const UJY_OrbData& OrbData = JY_Orb::GetOrbData();
	const FJY_OrbLevel& OrbLevel = OrbData.Levels[Level];
	NiagaraComponent->SetAsset(OrbLevel.NiagaraSystem);
	NiagaraComponent->SetRelativeScale3D(FVector(OrbLevel.Scale));
	NiagaraComponent->SetVariableLinearColor(JY_Orb::ColorParameterName, OrbLevel.Color);
	NiagaraComponent->SetVariableLinearColor(JY_Orb::DarkColorParameterName, OrbLevel.Color * JY_Orb::DarkColorScale);
	NiagaraComponent->Activate(true);
}

/* 반경 안에 생겨도 생성 때 겹침 검사로 불린다 (Actor.cpp:4855 UpdateInitialOverlaps) */
// [Server]
void AJY_Orb::NotifyActorBeginOverlap(AActor* OtherActor) //override
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (HasAuthority() == false)
		return;

	const APawn* PlayerPawn = Cast<APawn>(OtherActor);
	if (PlayerPawn == nullptr || PlayerPawn->IsPlayerControlled() == false)
		return;

	StartAttract(*PlayerPawn);
}

// [Server]
void AJY_Orb::StartAttract(const APawn& PlayerPawn)
{
	if (FlightSeconds > 0.0f)
		return;

	const UJY_OrbData& OrbData = JY_Orb::GetOrbData();
	const float Distance = FVector::Distance(GetActorLocation(), PlayerPawn.GetActorLocation());
	FlightSeconds = FMath::Clamp(Distance / OrbData.AttractSpeed, OrbData.MinFlightSeconds, OrbData.MaxFlightSeconds);
	AttractPawn = &PlayerPawn;

	/* 클라가 아는 서버 시각(GetServerWorldTimeSeconds)과 같은 기준 (GameStateBase.cpp:160) */
	const UWorld* World = GetWorld();
	AttractServerTime = World->GetTimeSeconds();
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ForceNetUpdate();

	/* 서버는 구슬을 옮기지 않고 시간만 잰다 — 위치를 보내면 클라에서 핑만큼 끊겨 보인다 */
	FTimerManager& TimerManager = World->GetTimerManager();
	TimerManager.SetTimer(AbsorbTimerHandle, this, &ThisClass::Absorb, FlightSeconds, false);
}

// [Server]
void AJY_Orb::Absorb()
{
	/* 바로 지우면 끌림 알림이 늦게 간 클라에서 날아오던 구슬이 사라진다 */
	const UJY_OrbData& OrbData = JY_Orb::GetOrbData();
	SetLifeSpan(OrbData.AbsorbedDestroyDelaySeconds);

	/* 날아오는 동안 플레이어가 죽어 Pawn이 사라졌으면 주지 않는다 */
	const APawn* PlayerPawn = AttractPawn.Get();
	if (PlayerPawn == nullptr)
		return;

	const FJY_OrbLevel& OrbLevel = OrbData.Levels[Level];

	/* 구슬이 나오는 전투 맵은 모두 BP_JY_GameMode (World Settings·GlobalDefaultGameMode) */
	AJY_GameMode* GameMode = GetWorld()->GetAuthGameMode<AJY_GameMode>();
	APlayerController* PlayerController = PlayerPawn->GetController<APlayerController>();
	GameMode->AddGold(PlayerController, OrbLevel.Gold);

	/* 플레이어 Pawn은 PlayerState의 ASC를 돌려준다 (AJY_Character — IAbilitySystemInterface) */
	UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(PlayerPawn);
	UJY_AbilitySystemComponent* JYASC = CastChecked<UJY_AbilitySystemComponent>(AbilitySystemComponent);
	JYASC->ReduceCooldowns(OrbLevel.CooldownReductionRate / JY_Orb::RateDenominator);
}

// [OwnClient]
void AJY_Orb::OnRep_FlightSeconds()
{
	if (FlightSeconds <= 0.0f)
		return;

	FlightStartLocation = GetActorLocation();
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetActorTickEnabled(true);
}

/* 클라의 서버 시계는 핑의 절반만큼 늦다(GameStateBase.cpp:169) — 평소엔 받은 순간 0부터, 늦게 받은 만큼만 빨리 날아온다 */
// [OwnClient]
void AJY_Orb::Tick(float DeltaSeconds) //override
{
	Super::Tick(DeltaSeconds);

	const UWorld* World = GetWorld();
	const APlayerController* PlayerController = World->GetFirstPlayerController();
	const APawn* PlayerPawn = PlayerController != nullptr ? PlayerController->GetPawn() : nullptr;
	if (PlayerPawn == nullptr)
	{
		FinishFlight(nullptr);
		return;
	}

	const FVector TargetLocation = PlayerPawn->GetActorLocation();
	const AGameStateBase* GameState = World->GetGameState();
	const double ElapsedSeconds = GameState->GetServerWorldTimeSeconds() - AttractServerTime;
	const float Progress = FMath::Max(static_cast<float>(ElapsedSeconds / FlightSeconds), 0.0f);
	if (Progress >= 1.0f)
	{
		FinishFlight(PlayerPawn);
		return;
	}

	/* 플레이어가 움직여도 지금 캡슐 중심을 향한다 — 도착 시각은 서버 흡수 시각 그대로 */
	SetActorLocation(FMath::Lerp(FlightStartLocation, TargetLocation, Progress));
}

// [OwnClient]
void AJY_Orb::FinishFlight(const APawn* PlayerPawn)
{
	SetActorTickEnabled(false);
	NiagaraComponent->Deactivate();
	NiagaraComponent->SetVisibility(false);

	if (PlayerPawn == nullptr)
		return;

	SetActorLocation(PlayerPawn->GetActorLocation());

	/* 그 자리에 두면 달리는 몸 뒤에 남는다 — 캡슐에 붙이고, 이펙트도 로컬 공간이라 파티클까지 따라온다 */
	const UJY_OrbData& OrbData = JY_Orb::GetOrbData();
	const FJY_OrbLevel& OrbLevel = OrbData.Levels[Level];
	USceneComponent* PlayerRootComponent = PlayerPawn->GetRootComponent();
	UNiagaraComponent* AbsorbComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(OrbData.AbsorbNiagaraSystem, PlayerRootComponent, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true, false);
	if (AbsorbComponent == nullptr)
		return;

	/* 첫 파티클이 나오기 전에 색을 넣으려고 꺼진 채로 만든 뒤 켠다 */
	AbsorbComponent->SetVariableLinearColor(JY_Orb::ColorParameterName, OrbLevel.Color);
	AbsorbComponent->Activate();
}

// [Server]
void AJY_Orb::SpawnDrop(UWorld& World, const UJY_EnemyDefinition& EnemyDefinition, const FVector& Location)
{
	/* 0~9999 — 만분율 10000이면 항상, 0이면 안 떨어진다 */
	if (FMath::RandHelper(10000) >= EnemyDefinition.OrbDropRate)
		return;

	SpawnOrb(World, EnemyDefinition.OrbLevel, Location);
}

// [Server]
void AJY_Orb::SpawnOrb(UWorld& World, int32 OrbLevel, const FVector& Location)
{
	const UJY_OrbData& OrbData = JY_Orb::GetOrbData();
	if (ensureMsgf(OrbData.Levels.IsValidIndex(OrbLevel), TEXT("OrbLevel %d 이 DA_JY_Orb 레벨 표에 없음"), OrbLevel) == false)
		return;

	/* 레벨은 클라 첫 값에 실리게, 반경은 생성 때 겹침 검사(UpdateInitialOverlaps) 전에 넣는다 */
	const FTransform SpawnTransform(Location);
	AJY_Orb* Orb = World.SpawnActorDeferred<AJY_Orb>(OrbData.OrbClass, SpawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Orb->Level = static_cast<uint8>(OrbLevel);
	Orb->SphereComponent->SetSphereRadius(OrbData.AttractRadius);
	Orb->FinishSpawning(SpawnTransform);
}

// [Server]
void AJY_Orb::AttractAll(UWorld& World)
{
	/* 데디 서버의 PC는 접속한 플레이어 것뿐 — 플레이어는 항상 한 명 */
	const APlayerController* PlayerController = World.GetFirstPlayerController();
	const APawn* PlayerPawn = PlayerController != nullptr ? PlayerController->GetPawn() : nullptr;
	if (PlayerPawn == nullptr)
		return;

	for (TActorIterator<AJY_Orb> It(&World); It; ++It)
	{
		It->StartAttract(*PlayerPawn);
	}
}
