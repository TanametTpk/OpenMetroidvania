// Copyright Epic Games, Inc. All Rights Reserved.

#include "SideScrollingBossEncounter.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "HealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "SideScrollingBossCube.h"
#include "SideScrollingBossLaser.h"
#include "SideScrollingBossPlatform.h"
#include "SideScrollingBossPresentation.h"
#include "SideScrollingBossProjectile.h"
#include "SideScrollingBossState.h"
#include "SideScrollingGameMode.h"
#include "SideScrollingPlayerController.h"
#include "UObject/ConstructorHelpers.h"

ASideScrollingBossEncounter::ASideScrollingBossEncounter()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	EntranceBarrier = CreateDefaultSubobject<UBoxComponent>(TEXT("EntranceBarrier"));
	EntranceBarrier->SetupAttachment(SceneRoot);
	EntranceBarrier->SetRelativeLocation(FVector(-1780.0f, 0.0f, 900.0f));
	EntranceBarrier->SetBoxExtent(FVector(55.0f, 350.0f, 900.0f));
	EntranceBarrier->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EntranceBarrier->SetCollisionResponseToAllChannels(ECR_Ignore);
	EntranceBarrier->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);

	BarrierMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BarrierVisual"));
	BarrierMesh->SetupAttachment(EntranceBarrier);
	BarrierMesh->SetRelativeScale3D(FVector(1.1f, 6.0f, 18.0f));
	BarrierMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BarrierMesh->SetHiddenInGame(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeAsset.Succeeded())
	{
		BarrierMesh->SetStaticMesh(CubeAsset.Object);
	}

	ArenaCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ArenaCamera"));
	ArenaCamera->SetupAttachment(SceneRoot);
	ArenaCamera->SetRelativeLocation(FVector(0.0f, 1000.0f, 900.0f));
	ArenaCamera->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	ArenaCamera->SetFieldOfView(125.0f);

	BossClass = ASideScrollingBossCube::StaticClass();
	ProjectileClass = ASideScrollingBossProjectile::StaticClass();
	LaserClass = ASideScrollingBossLaser::StaticClass();
	PlatformClass = ASideScrollingBossPlatform::StaticClass();

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultCubeMaterial(
		TEXT("/Game/Variant_SideScrolling/Combat/Boss/Materials/M_BossCube.M_BossCube"));
	if (DefaultCubeMaterial.Succeeded())
	{
		CubeMaterial = DefaultCubeMaterial.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultHazardMaterial(
		TEXT("/Game/Variant_SideScrolling/Combat/Boss/Materials/M_BossHazard.M_BossHazard"));
	if (DefaultHazardMaterial.Succeeded())
	{
		HazardMaterial = DefaultHazardMaterial.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultTelegraphMaterial(
		TEXT("/Game/Variant_SideScrolling/Combat/Boss/Materials/M_BossTelegraph.M_BossTelegraph"));
	if (DefaultTelegraphMaterial.Succeeded())
	{
		TelegraphMaterial = DefaultTelegraphMaterial.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultPlatformMaterial(
		TEXT("/Game/Variant_SideScrolling/Combat/Boss/Materials/M_DemonThrone.M_DemonThrone"));
	if (DefaultPlatformMaterial.Succeeded())
	{
		PlatformMaterial = DefaultPlatformMaterial.Object;
	}
}

void ASideScrollingBossEncounter::BeginPlay()
{
	Super::BeginPlay();
	ApplyArenaMaterials();

	if (PresentationActor)
	{
		PresentationActor->SetFinaleChargeActive(false);
		PresentationActor->SetThroneCameraActive(false);
	}
	else
	{
		UE_LOG(LogTemp, Warning,
			TEXT("%s has no Presentation Actor assigned. Combat will run with arena-camera fallbacks."),
			*GetName());
	}
}

void ASideScrollingBossEncounter::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	CleanupEncounter(false);
	Super::EndPlay(EndPlayReason);
}

void ASideScrollingBossEncounter::ConfigureEncounter(
	ESideScrollingBossEncounterMode NewMode,
	int32 NewRebellionDifficultyTier)
{
	if (bEncounterStarted || bFinishingEncounter)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("%s ignored ConfigureEncounter while an encounter is active."), *GetName());
		return;
	}

	EncounterMode = NewMode;
	RebellionDifficultyTier = FMath::Max(1, NewRebellionDifficultyTier);
}

void ASideScrollingBossEncounter::SetEncounterEnabled(bool bEnabled)
{
	bEncounterEnabled = bEnabled;
}

int32 ASideScrollingBossEncounter::GetEffectiveCycleIndex() const
{
	const int32 DifficultyOffset = EncounterMode == ESideScrollingBossEncounterMode::RebellionDuel
		? FMath::Min(FMath::Max(1, RebellionDifficultyTier), 3)
		: 0;
	return CycleIndex + DifficultyOffset;
}

float ASideScrollingBossEncounter::GetConfiguredBossMaxHealth() const
{
	constexpr float BaseBossMaxHealth = 20.0f;
	if (EncounterMode != ESideScrollingBossEncounterMode::RebellionDuel)
	{
		return BaseBossMaxHealth;
	}

	return FMath::RoundToFloat(
		BaseBossMaxHealth * (1.0f + 0.35f * FMath::Max(1, RebellionDifficultyTier)));
}

void ASideScrollingBossEncounter::StartEncounter()
{
	StartEncounterForPawn(UGameplayStatics::GetPlayerPawn(this, 0));
}

void ASideScrollingBossEncounter::ReceiveTrigger_Implementation(const FTriggerReceiverContext& Context)
{
	StartEncounterForPawn(Context.TriggeringPawn);
}

void ASideScrollingBossEncounter::StartEncounterForPawn(APawn* InPlayerPawn)
{
	if (!bEncounterEnabled || bEncounterStarted || bFinishingEncounter)
	{
		return;
	}

	if (!IsValid(InPlayerPawn) || !InPlayerPawn->IsPlayerControlled())
	{
		return;
	}

	UHealthComponent* TriggeringPlayerHealth = InPlayerPawn->FindComponentByClass<UHealthComponent>();
	if (!TriggeringPlayerHealth || TriggeringPlayerHealth->GetTeam() != ECombatTeam::Player)
	{
		return;
	}

	PlayerPawn = InPlayerPawn;
	PlayerHealth = TriggeringPlayerHealth;
	bEncounterStarted = true;
	bResultBroadcast = false;
	CycleIndex = 0;
	EntranceBarrier->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	BarrierMesh->SetHiddenInGame(false);

	if (ASideScrollingPlayerController* Controller =
		Cast<ASideScrollingPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		Controller->SetAutomaticRespawnEnabled(false);
	}

	PlayerHealth->OnDeath.AddUniqueDynamic(this, &ASideScrollingBossEncounter::HandlePlayerDeath);
	SpawnBoss();
	if (!BossCube)
	{
		UE_LOG(LogTemp, Error, TEXT("%s could not spawn its configured boss class."), *GetName());
		FinishEncounter(ESideScrollingBossEncounterResult::Aborted);
		return;
	}

	BossCube->GetHealthComponent()->OnHealthChanged.AddUniqueDynamic(
		this, &ASideScrollingBossEncounter::HandleBossHealthChanged);
	if (ASideScrollingGameMode* GameMode =
		Cast<ASideScrollingGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GameMode->RegisterBossHealth(BossCube->GetHealthComponent(), BossDisplayName);
	}

	if (PresentationActor)
	{
		PresentationActor->NotifyEncounterStarted();
	}
	SwitchToArenaCamera(0.75f);
	TransitionTo(USideScrollingBossIntroState::StaticClass());
}

void ASideScrollingBossEncounter::TriggerFinale()
{
	if (UsesStoryForcedLoss()
		&& bEncounterStarted
		&& EncounterState != ESideScrollingBossEncounterState::Finale
		&& EncounterState != ESideScrollingBossEncounterState::Defeat)
	{
		TransitionTo(USideScrollingBossFinaleState::StaticClass());
	}
}

void ASideScrollingBossEncounter::FinishEncounter(ESideScrollingBossEncounterResult Result)
{
	if (!bEncounterStarted || bFinishingEncounter || bResultBroadcast)
	{
		return;
	}

	bFinishingEncounter = true;
	bResultBroadcast = true;
	CleanupEncounter(true);
	bFinishingEncounter = false;
	OnEncounterResolved.Broadcast(Result);
}

void ASideScrollingBossEncounter::CleanupEncounter(bool bRestorePlayerView)
{
	if (CurrentState)
	{
		CurrentState->Exit();
		CurrentState = nullptr;
	}

	ClearBossHazards();
	RetractPlatforms(0.0f);

	if (PlayerHealth)
	{
		PlayerHealth->OnDeath.RemoveAll(this);
	}
	if (BossCube)
	{
		if (UHealthComponent* BossHealth = BossCube->GetHealthComponent())
		{
			BossHealth->OnHealthChanged.RemoveAll(this);
		}
		BossCube->SetDamageable(false);
		BossCube->Destroy();
		BossCube = nullptr;
	}

	for (ASideScrollingBossPlatform* Platform : BossPlatforms)
	{
		if (IsValid(Platform))
		{
			Platform->Destroy();
		}
	}
	BossPlatforms.Empty();

	EntranceBarrier->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BarrierMesh->SetHiddenInGame(true);
	ArenaCamera->SetActive(false);

	if (ASideScrollingGameMode* GameMode =
		Cast<ASideScrollingGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GameMode->ClearBossHealth();
	}
	if (PresentationActor)
	{
		PresentationActor->SetFinaleChargeActive(false);
		PresentationActor->SetThroneCameraActive(false);
	}

	if (bRestorePlayerView && IsValid(PlayerPawn))
	{
		if (APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0))
		{
			Controller->SetViewTargetWithBlend(PlayerPawn, 0.2f);
		}
	}

	PlayerPawn = nullptr;
	PlayerHealth = nullptr;
	EncounterState = ESideScrollingBossEncounterState::Dormant;
	ActivePattern = ESideScrollingBossPattern::None;
	CycleIndex = 0;
	bEncounterStarted = false;
}

void ASideScrollingBossEncounter::TransitionTo(TSubclassOf<USideScrollingBossState> StateClass)
{
	USideScrollingBossState* PreviousState = CurrentState;
	CurrentState = nullptr;
	if (PreviousState)
	{
		PreviousState->Exit();
	}

	if (!StateClass)
	{
		SetStatePresentation(ESideScrollingBossEncounterState::Dormant, ESideScrollingBossPattern::None);
		return;
	}

	CurrentState = NewObject<USideScrollingBossState>(this, StateClass);
	if (CurrentState)
	{
		CurrentState->Initialize(this);
		CurrentState->Enter();
	}
}

void ASideScrollingBossEncounter::SetStatePresentation(
	ESideScrollingBossEncounterState NewState, ESideScrollingBossPattern NewPattern)
{
	const ESideScrollingBossEncounterState PreviousState = EncounterState;
	EncounterState = NewState;
	ActivePattern = NewPattern;
	if (PresentationActor
		&& NewState == ESideScrollingBossEncounterState::Exhausted
		&& PreviousState != ESideScrollingBossEncounterState::Exhausted)
	{
		PresentationActor->NotifyBossExhausted();
	}
}

void ASideScrollingBossEncounter::BeginAttackCycle()
{
	++CycleIndex;
	SetStatePresentation(ESideScrollingBossEncounterState::Attacking, ESideScrollingBossPattern::None);
	ClearBossHazards();

	if (BossCube)
	{
		BossCube->SetDamageable(false);
		BossCube->SetFlightMode(true);
		BossCube->MoveToLocation(GetActorLocation() + FVector(0.0f, 0.0f, 1100.0f), 0.7f);
	}
}

void ASideScrollingBossEncounter::SpawnBoss()
{
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FTransform SpawnTransform = PresentationActor
		? PresentationActor->GetArtifactSpawnTransform()
		: FTransform(FRotator::ZeroRotator, GetActorLocation() + FVector(0.0f, 0.0f, 1100.0f));
	BossCube = GetWorld()->SpawnActor<ASideScrollingBossCube>(
		BossClass, SpawnTransform, SpawnParameters);
	if (BossCube)
	{
		BossCube->GetHealthComponent()->SetMaxHealth(GetConfiguredBossMaxHealth(), true);
		BossCube->SetVisualMaterial(CubeMaterial);
		BossCube->SetDamageable(false);
		BossCube->SetFlightMode(true);
	}
}

ASideScrollingBossProjectile* ASideScrollingBossEncounter::SpawnBossProjectile(
	const FVector& Location, const FVector& Direction, float Speed)
{
	FActorSpawnParameters Parameters;
	Parameters.Owner = this;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ASideScrollingBossProjectile* Projectile = GetWorld()->SpawnActor<ASideScrollingBossProjectile>(
		ProjectileClass, Location, FRotator::ZeroRotator, Parameters);
	if (Projectile)
	{
		Projectile->Initialize(Direction, Speed, 1.0f, this, HazardMaterial);
		ActiveHazards.Add(Projectile);
	}
	return Projectile;
}

ASideScrollingBossLaser* ASideScrollingBossEncounter::SpawnBossLaser(
	const FVector& Location, const FSideScrollingBossLaserSpec& Spec)
{
	FActorSpawnParameters Parameters;
	Parameters.Owner = this;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ASideScrollingBossLaser* Laser = GetWorld()->SpawnActor<ASideScrollingBossLaser>(
		LaserClass, Location, FRotator::ZeroRotator, Parameters);
	if (Laser)
	{
		Laser->Initialize(Spec, this, TelegraphMaterial, HazardMaterial);
		ActiveHazards.Add(Laser);
	}
	return Laser;
}

void ASideScrollingBossEncounter::ClearBossHazards()
{
	for (const TWeakObjectPtr<AActor>& Hazard : ActiveHazards)
	{
		if (Hazard.IsValid())
		{
			Hazard->Destroy();
		}
	}
	ActiveHazards.Empty();
}

void ASideScrollingBossEncounter::EnsurePlatforms()
{
	BossPlatforms.RemoveAll([](const TObjectPtr<ASideScrollingBossPlatform>& Platform)
	{
		return !IsValid(Platform);
	});
	if (BossPlatforms.Num() == 3)
	{
		return;
	}

	for (ASideScrollingBossPlatform* Platform : BossPlatforms)
	{
		if (IsValid(Platform))
		{
			Platform->Destroy();
		}
	}
	BossPlatforms.Empty();

	const TArray<FVector> Locations = GetPlatformFormationLocations(0);
	for (const FVector& Location : Locations)
	{
		const FVector RetractedLocation(Location.X, Location.Y, GetActorLocation().Z - 120.0f);
		FActorSpawnParameters Parameters;
		Parameters.Owner = this;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ASideScrollingBossPlatform* Platform = GetWorld()->SpawnActor<ASideScrollingBossPlatform>(
			PlatformClass, RetractedLocation, FRotator::ZeroRotator, Parameters);
		if (Platform)
		{
			Platform->Initialize(
				RetractedLocation, PlatformSize, PlatformMaterial ? PlatformMaterial.Get() : CubeMaterial.Get());
			BossPlatforms.Add(Platform);
		}
	}
}

void ASideScrollingBossEncounter::DeployPlatforms(int32 FormationIndex)
{
	EnsurePlatforms();
	MovePlatformsToFormation(FormationIndex, 0.65f);
}

void ASideScrollingBossEncounter::MovePlatformsToFormation(int32 FormationIndex, float Duration)
{
	const TArray<FVector> Locations = GetPlatformFormationLocations(FormationIndex);
	for (int32 Index = 0; Index < BossPlatforms.Num() && Index < Locations.Num(); ++Index)
	{
		if (IsValid(BossPlatforms[Index]))
		{
			BossPlatforms[Index]->MoveToLocation(Locations[Index], Duration);
		}
	}
}

void ASideScrollingBossEncounter::RetractPlatforms(float Duration)
{
	for (ASideScrollingBossPlatform* Platform : BossPlatforms)
	{
		if (IsValid(Platform))
		{
			Platform->Retract(Duration);
		}
	}
}

TArray<FVector> ASideScrollingBossEncounter::GetPlatformFormationLocations(int32 FormationIndex) const
{
	const FVector Center = GetActorLocation();
	const bool bAlternate = FMath::Abs(FormationIndex) % 2 == 1;
	const TArray<float> XOffsets = bAlternate
		? TArray<float>{-730.0f, -180.0f, 730.0f}
		: TArray<float>{-1170.0f, 180.0f, 1170.0f};

	TArray<FVector> Locations;
	Locations.Reserve(XOffsets.Num());
	for (const float XOffset : XOffsets)
	{
		Locations.Add(Center + FVector(XOffset, 0.0f, PlatformCenterHeight));
	}
	return Locations;
}

void ASideScrollingBossEncounter::BeginFinalePresentation()
{
	SetStatePresentation(ESideScrollingBossEncounterState::Finale, ESideScrollingBossPattern::None);
	ClearBossHazards();
	RetractPlatforms(0.35f);

	if (BossCube)
	{
		BossCube->SetDamageable(false);
		BossCube->SetFlightMode(false);
		const FVector FinaleLocation = PresentationActor
			? PresentationActor->GetArtifactSpawnTransform().GetLocation()
			: GetActorLocation() + FVector(0.0f, 0.0f, 1100.0f);
		BossCube->MoveToLocation(FinaleLocation, 0.8f);
	}

	if (PresentationActor)
	{
		PresentationActor->SetFinaleChargeActive(true);
		PresentationActor->NotifyFinaleStarted();
	}
	SwitchToThroneCamera(0.55f);
}

void ASideScrollingBossEncounter::ReturnToArenaCamera()
{
	SwitchToArenaCamera(0.35f);
}

void ASideScrollingBossEncounter::FireFinalLaser()
{
	if (EncounterState != ESideScrollingBossEncounterState::Finale)
	{
		return;
	}

	FSideScrollingBossLaserSpec Spec;
	Spec.Orientation = ESideScrollingBossLaserOrientation::Horizontal;
	Spec.Length = ArenaHalfWidth * 2.0f;
	Spec.Thickness = 140.0f;
	Spec.TelegraphDuration = 0.35f;
	Spec.ActiveDuration = 1.65f;
	Spec.Damage = 1000.0f;

	const FVector LaserOrigin = BossCube
		? BossCube->GetActorLocation()
		: GetActorLocation() + FVector(0.0f, 0.0f, 1100.0f);
	if (ASideScrollingBossLaser* Laser = SpawnBossLaser(LaserOrigin, Spec))
	{
		// Start aimed straight down, then rotate until the beam is horizontal to the right.
		Laser->SetRotationSweep(-90.0f, 0.0f);
	}
}

void ASideScrollingBossEncounter::BeginDefeatPresentation()
{
	SetStatePresentation(ESideScrollingBossEncounterState::Defeat, ESideScrollingBossPattern::None);
	ClearBossHazards();
	RetractPlatforms(0.35f);
	if (BossCube)
	{
		BossCube->SetDamageable(false);
		BossCube->SetFlightMode(false);
	}
	if (PresentationActor)
	{
		PresentationActor->NotifyDefeat();
	}

	if (ASideScrollingGameMode* GameMode =
		Cast<ASideScrollingGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GameMode->ClearBossHealth();
	}

	if (ASideScrollingPlayerController* Controller =
		Cast<ASideScrollingPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		Controller->SetAutomaticRespawnEnabled(false);
		Controller->SetCinematicMode(true, true, true, true, true);
		if (Controller->PlayerCameraManager)
		{
			Controller->PlayerCameraManager->StartCameraFade(
				0.0f, 1.0f, 1.25f, FLinearColor::Black, false, true);
		}
	}
}

void ASideScrollingBossEncounter::FinishDefeatFade()
{
	OnDefeatTransitionReady.Broadcast();
}

void ASideScrollingBossEncounter::HandlePlayerDeath(FCombatHitData KillingHit)
{
	if (bEncounterStarted && EncounterState != ESideScrollingBossEncounterState::Defeat)
	{
		if (EncounterMode == ESideScrollingBossEncounterMode::RebellionDuel)
		{
			FinishEncounter(ESideScrollingBossEncounterResult::PlayerLost);
		}
		else
		{
			TransitionTo(USideScrollingBossDefeatState::StaticClass());
		}
	}
}

void ASideScrollingBossEncounter::HandleBossHealthChanged(float CurrentHealth, float MaxHealth)
{
	if (bEncounterStarted
		&& EncounterMode == ESideScrollingBossEncounterMode::RebellionDuel
		&& CurrentHealth <= 0.0f)
	{
		FinishEncounter(ESideScrollingBossEncounterResult::PlayerWon);
		return;
	}

	if (CurrentState)
	{
		CurrentState->HandleBossHealthChanged(CurrentHealth, MaxHealth);
	}
}

void ASideScrollingBossEncounter::SwitchToArenaCamera(float BlendTime)
{
	if (!ArenaCamera)
	{
		return;
	}

	ArenaCamera->SetActive(true);
	if (PresentationActor)
	{
		PresentationActor->SetThroneCameraActive(false);
	}
	if (APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0))
	{
		Controller->SetViewTargetWithBlend(this, BlendTime);
	}
}

void ASideScrollingBossEncounter::SwitchToThroneCamera(float BlendTime)
{
	if (!PresentationActor || !PresentationActor->GetThroneCamera())
	{
		SwitchToArenaCamera(BlendTime);
		return;
	}

	ArenaCamera->SetActive(false);
	PresentationActor->SetThroneCameraActive(true);
	if (APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0))
	{
		Controller->SetViewTargetWithBlend(PresentationActor, BlendTime);
	}
}

void ASideScrollingBossEncounter::ApplyArenaMaterials()
{
	if (TelegraphMaterial)
	{
		BarrierMesh->SetMaterial(0, TelegraphMaterial);
	}
}

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Misc/AutomationTest.h"

namespace
{
	UWorld* FindBossAutomationWorld()
	{
		if (!GEngine)
		{
			return nullptr;
		}

		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (UWorld* World = Context.World())
			{
				if (Context.WorldType == EWorldType::Editor || Context.WorldType == EWorldType::PIE)
				{
					return World;
				}
			}
		}
		return nullptr;
	}

	ASideScrollingBossEncounter* SpawnTransientBossEncounter(UWorld* World)
	{
		if (!World)
		{
			return nullptr;
		}

		FActorSpawnParameters Parameters;
		Parameters.ObjectFlags |= RF_Transient;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World->SpawnActor<ASideScrollingBossEncounter>(
			FVector(500000.0f, 500000.0f, 500000.0f), FRotator::ZeroRotator, Parameters);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBossStateTransitionTest,
	"OpenMetroidvania.Combat.Boss.StateTransitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBossStateTransitionTest::RunTest(const FString& Parameters)
{
	ASideScrollingBossEncounter* Encounter = SpawnTransientBossEncounter(FindBossAutomationWorld());
	if (!TestNotNull(TEXT("Transient encounter is created"), Encounter))
	{
		return false;
	}

	Encounter->TransitionTo(USideScrollingBossIntroState::StaticClass());
	TestEqual(TEXT("Intro state updates lifecycle"), Encounter->GetEncounterState(),
		ESideScrollingBossEncounterState::Intro);
	TestEqual(TEXT("Intro has no active pattern"), Encounter->GetActivePattern(),
		ESideScrollingBossPattern::None);

	Encounter->TransitionTo(USideScrollingBossFanVolleyState::StaticClass());
	TestEqual(TEXT("Fan state is attacking"), Encounter->GetEncounterState(),
		ESideScrollingBossEncounterState::Attacking);
	TestEqual(TEXT("Fan pattern is exposed"), Encounter->GetActivePattern(),
		ESideScrollingBossPattern::FanVolley);
	TestEqual(TEXT("Starting fan state advances the cycle"), Encounter->GetCycleIndex(), 1);

	Encounter->TransitionTo(USideScrollingBossLaneLaserState::StaticClass());
	TestEqual(TEXT("Lane state exposes vertical laser pattern"), Encounter->GetActivePattern(),
		ESideScrollingBossPattern::VerticalLanes);

	Encounter->TransitionTo(TSubclassOf<USideScrollingBossState>());
	Encounter->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBossPlatformFormationTest,
	"OpenMetroidvania.Combat.Boss.PlatformFormations",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBossPlatformFormationTest::RunTest(const FString& Parameters)
{
	ASideScrollingBossEncounter* Encounter = SpawnTransientBossEncounter(FindBossAutomationWorld());
	if (!TestNotNull(TEXT("Transient encounter is created"), Encounter))
	{
		return false;
	}

	const TArray<FVector> FirstFormation = Encounter->GetPlatformFormationLocations(0);
	const TArray<FVector> AlternateFormation = Encounter->GetPlatformFormationLocations(1);
	TestEqual(TEXT("First formation has three platforms"), FirstFormation.Num(), 3);
	TestEqual(TEXT("Alternate formation has three platforms"), AlternateFormation.Num(), 3);

	for (int32 Index = 0; Index < FirstFormation.Num(); ++Index)
	{
		TestTrue(TEXT("Platforms stay inside arena width"),
			FMath::Abs(FirstFormation[Index].X - Encounter->GetArenaCenter().X)
				< Encounter->GetArenaHalfWidth());
		TestTrue(TEXT("Alternate formation moves every platform"),
			!FirstFormation[Index].Equals(AlternateFormation[Index]));
	}

	Encounter->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBossRebellionDifficultyTest,
	"OpenMetroidvania.Combat.Boss.RebellionDifficulty",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBossRebellionDifficultyTest::RunTest(const FString& Parameters)
{
	ASideScrollingBossEncounter* Encounter = SpawnTransientBossEncounter(FindBossAutomationWorld());
	if (!TestNotNull(TEXT("Transient encounter is created"), Encounter))
	{
		return false;
	}

	Encounter->ConfigureEncounter(ESideScrollingBossEncounterMode::StoryForcedLoss, 99);
	TestEqual(TEXT("Story mode keeps the original maximum health"),
		Encounter->GetConfiguredBossMaxHealth(), 20.0f);
	TestEqual(TEXT("Story mode has no attack-cycle offset"),
		Encounter->GetEffectiveCycleIndex(), 0);

	Encounter->ConfigureEncounter(ESideScrollingBossEncounterMode::RebellionDuel, 1);
	TestEqual(TEXT("First rebellion tier has 27 maximum health"),
		Encounter->GetConfiguredBossMaxHealth(), 27.0f);
	TestEqual(TEXT("First rebellion tier adds one attack-cycle step"),
		Encounter->GetEffectiveCycleIndex(), 1);

	Encounter->ConfigureEncounter(ESideScrollingBossEncounterMode::RebellionDuel, 2);
	TestEqual(TEXT("Second rebellion tier has 34 maximum health"),
		Encounter->GetConfiguredBossMaxHealth(), 34.0f);
	TestEqual(TEXT("Second rebellion tier adds two attack-cycle steps"),
		Encounter->GetEffectiveCycleIndex(), 2);

	Encounter->ConfigureEncounter(ESideScrollingBossEncounterMode::RebellionDuel, 12);
	TestEqual(TEXT("Attack-cycle difficulty offset caps at three"),
		Encounter->GetEffectiveCycleIndex(), 3);

	Encounter->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBossEncounterEnabledGateTest,
	"OpenMetroidvania.Combat.Boss.EncounterEnabledGate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBossEncounterEnabledGateTest::RunTest(const FString& Parameters)
{
	ASideScrollingBossEncounter* Encounter = SpawnTransientBossEncounter(FindBossAutomationWorld());
	if (!TestNotNull(TEXT("Transient encounter is created"), Encounter))
	{
		return false;
	}

	TestTrue(TEXT("Encounter starts enabled by default"), Encounter->IsEncounterEnabled());
	Encounter->SetEncounterEnabled(false);
	TestFalse(TEXT("Encounter can be disabled by its owning progression flow"),
		Encounter->IsEncounterEnabled());
	Encounter->SetEncounterEnabled(true);
	TestTrue(TEXT("Encounter can be re-enabled"), Encounter->IsEncounterEnabled());

	Encounter->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBossCompanionVulnerabilityTagTest,
	"OpenMetroidvania.Combat.Boss.CompanionVulnerabilityTag",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBossCompanionVulnerabilityTagTest::RunTest(const FString& Parameters)
{
	UWorld* World = FindBossAutomationWorld();
	if (!TestNotNull(TEXT("Automation world exists"), World))
	{
		return false;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.ObjectFlags |= RF_Transient;
	SpawnParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ASideScrollingBossCube* Cube = World->SpawnActor<ASideScrollingBossCube>(
		FVector(500000.0f, 500000.0f, 501000.0f), FRotator::ZeroRotator, SpawnParameters);
	if (!TestNotNull(TEXT("Transient boss cube is created"), Cube))
	{
		return false;
	}

	TestTrue(TEXT("Boss cube is tagged as a boss"), Cube->ActorHasTag(TEXT("Boss")));
	TestFalse(TEXT("Boss cube starts protected from companion damage"),
		Cube->ActorHasTag(TEXT("CompanionVulnerable")));
	Cube->SetDamageable(true);
	TestTrue(TEXT("Damageable window enables companion damage"),
		Cube->ActorHasTag(TEXT("CompanionVulnerable")));
	Cube->SetDamageable(false);
	TestFalse(TEXT("Closing the damage window removes companion vulnerability"),
		Cube->ActorHasTag(TEXT("CompanionVulnerable")));

	Cube->Destroy();
	return true;
}

#endif
