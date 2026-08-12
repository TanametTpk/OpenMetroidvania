// Copyright Epic Games, Inc. All Rights Reserved.

#include "Variant_SideScrolling/Companion/DemonLordCompanionDirector.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/ArrowComponent.h"
#include "Components/SceneComponent.h"
#include "DialogueSystem/DialogueSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "OpenMetroidvania.h"
#include "TimerManager.h"
#include "TriggerSystem/TeleportDestination.h"
#include "Variant_SideScrolling/Combat/AI/SideScrollingCombatEnemy.h"
#include "Variant_SideScrolling/Combat/Boss/SideScrollingBossCube.h"
#include "Variant_SideScrolling/Combat/Boss/SideScrollingBossEncounter.h"
#include "Variant_SideScrolling/Companion/CompanionAssistActor.h"
#include "Variant_SideScrolling/Companion/CompanionGiftPickup.h"
#include "Variant_SideScrolling/Companion/CompanionRebellionArena.h"
#include "Variant_SideScrolling/Companion/DemonLordCompanionSubsystem.h"
#include "Variant_SideScrolling/SideScrollingCharacter.h"
#include "Variant_SideScrolling/SideScrollingPlayerController.h"
#include "WorldPartition/DataLayer/DataLayerAsset.h"
#include "WorldPartition/DataLayer/DataLayerManager.h"

namespace CompanionDirectorTags
{
	const FName Immune(TEXT("CompanionImmune"));
	const FName Boss(TEXT("Boss"));
	const FName BossVulnerable(TEXT("CompanionVulnerable"));
	// Level designers select the story destination by applying this actor tag.
	const FName PostBossTeleport(TEXT("PostBossTeleport"));
}

ADemonLordCompanionDirector::ADemonLordCompanionDirector()
{
	PrimaryActorTick.bCanEverTick = false;
	bIsSpatiallyLoaded = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	PostBossSpawn = CreateDefaultSubobject<UArrowComponent>(TEXT("PostBossSpawn"));
	PostBossSpawn->SetupAttachment(SceneRoot);
	PostBossSpawn->SetRelativeLocation(FVector(0.0f, 0.0f, 100.0f));

	AssistActorClass = ACompanionAssistActor::StaticClass();
	NormalEnemyClass = ASideScrollingCombatEnemy::StaticClass();
}

ADemonLordCompanionDirector* ADemonLordCompanionDirector::FindForWorld(
	const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<ADemonLordCompanionDirector> It(World); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

void ADemonLordCompanionDirector::BeginPlay()
{
	Super::BeginPlay();

	CompanionSubsystem = GetGameInstance()
		? GetGameInstance()->GetSubsystem<UDemonLordCompanionSubsystem>()
		: nullptr;
	if (!CompanionSubsystem)
	{
		UE_LOG(LogOpenMetroidvania, Error,
			TEXT("%s could not resolve UDemonLordCompanionSubsystem."), *GetName());
		return;
	}

	CompanionSubsystem->OnCompanionSnapshotChanged.AddUniqueDynamic(
		this, &ADemonLordCompanionDirector::HandleCompanionSnapshotChanged);

	if (!StoryBossEncounter)
	{
		for (TActorIterator<ASideScrollingBossEncounter> It(GetWorld()); It; ++It)
		{
			if (It->UsesStoryForcedLoss())
			{
				StoryBossEncounter = *It;
				break;
			}
		}
	}
	if (StoryBossEncounter)
	{
		StoryBossEncounter->OnDefeatTransitionReady.AddUniqueDynamic(
			this, &ADemonLordCompanionDirector::HandleStoryDefeatTransitionReady);
		StoryBossEncounter->SetEncounterEnabled(
			CompanionSubsystem->GetSnapshot().State == ECompanionBondState::Locked);
	}

	for (TActorIterator<ACompanionGiftPickup> It(GetWorld()); It; ++It)
	{
		RegisterGiftPickup(*It);
	}
	for (TActorIterator<ACompanionRebellionArena> It(GetWorld()); It; ++It)
	{
		RegisterRebellionArena(*It);
	}

	SynchronizeArenaPreload(CompanionSubsystem->GetSnapshot());
}

void ADemonLordCompanionDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bEndPlayInProgress = true;
	GetWorldTimerManager().ClearTimer(FlowTimer);
	GetWorldTimerManager().ClearTimer(ArenaReadyPollTimer);

	if (CompanionSubsystem)
	{
		CompanionSubsystem->OnCompanionSnapshotChanged.RemoveAll(this);
	}
	if (StoryBossEncounter)
	{
		StoryBossEncounter->OnDefeatTransitionReady.RemoveAll(this);
	}
	if (ActiveAssist.IsValid())
	{
		ActiveAssist->OnAssistFinished.RemoveAll(this);
	}
	if (ActiveArena.IsValid() && ActiveArena->GetBossEncounter())
	{
		ActiveArena->GetBossEncounter()->OnEncounterResolved.RemoveAll(this);
	}
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UDialogueSubsystem* Dialogue =
			GameInstance->GetSubsystem<UDialogueSubsystem>())
		{
			Dialogue->OnDialogueEnded.RemoveAll(this);
			Dialogue->OnDialogueFailed.RemoveAll(this);
		}
	}
	for (TActorIterator<ACompanionGiftPickup> It(GetWorld()); It; ++It)
	{
		It->OnGiftRequested.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

bool ADemonLordCompanionDirector::RequestAssist(APawn* Requester)
{
	if (!CompanionSubsystem || !IsValid(Requester) || Requester->GetWorld() != GetWorld())
	{
		return false;
	}
	if (FlowState != ECompanionRebellionFlowState::Idle || ActiveAssist.IsValid())
	{
		return RejectAssistRequest(NSLOCTEXT(
			"CompanionAssist", "Busy", "Demon Lord is still casting"));
	}

	APlayerController* PlayerController = Cast<APlayerController>(Requester->GetController());
	if (!PlayerController)
	{
		return RejectAssistRequest(NSLOCTEXT(
			"CompanionAssist", "NoPlayerView", "Companion assist requires an active player view"));
	}

	ECompanionAssistTier Tier;
	if (!CompanionSubsystem->TryGetAssistTier(Tier))
	{
		return RejectAssistRequest(NSLOCTEXT(
			"CompanionAssist", "Unavailable", "Companion assist is unavailable"));
	}

	TArray<AActor*> Targets;
	if (NormalEnemyClass)
	{
		TArray<AActor*> NormalEnemies;
		UGameplayStatics::GetAllActorsOfClass(this, NormalEnemyClass, NormalEnemies);
		for (AActor* Candidate : NormalEnemies)
		{
			const UHealthComponent* Health = IsValid(Candidate)
				? Candidate->FindComponentByClass<UHealthComponent>() : nullptr;
			if (Health && Health->IsAlive() && Candidate->HasActorBegunPlay()
				&& !Candidate->IsHidden() && !Candidate->ActorHasTag(CompanionDirectorTags::Immune))
			{
				if (IsInsideAssistViewport(Candidate, PlayerController))
				{
					Targets.AddUnique(Candidate);
				}
			}
		}
	}

	TArray<AActor*> Bosses;
	UGameplayStatics::GetAllActorsOfClass(this, ASideScrollingBossCube::StaticClass(), Bosses);
	for (AActor* Candidate : Bosses)
	{
		const UHealthComponent* Health = IsValid(Candidate)
			? Candidate->FindComponentByClass<UHealthComponent>() : nullptr;
		if (Health && Health->IsAlive() && Candidate->HasActorBegunPlay()
			&& Candidate->ActorHasTag(CompanionDirectorTags::Boss)
			&& Candidate->ActorHasTag(CompanionDirectorTags::BossVulnerable)
			&& !Candidate->ActorHasTag(CompanionDirectorTags::Immune)
			&& IsInsideAssistViewport(Candidate, PlayerController))
		{
			Targets.AddUnique(Candidate);
		}
	}

	const FVector RequestLocation = Requester->GetActorLocation();
	Targets.Sort([RequestLocation](const AActor& Left, const AActor& Right)
	{
		const double LeftDistance = FVector::DistSquared(RequestLocation, Left.GetActorLocation());
		const double RightDistance = FVector::DistSquared(RequestLocation, Right.GetActorLocation());
		if (!FMath::IsNearlyEqual(LeftDistance, RightDistance))
		{
			return LeftDistance < RightDistance;
		}
		return Left.GetName() < Right.GetName();
	});

	const int32 TargetLimit = Tier == ECompanionAssistTier::High
		? MAX_int32 : Tier == ECompanionAssistTier::Medium ? 3 : 1;
	if (Targets.Num() > TargetLimit)
	{
		Targets.SetNum(TargetLimit);
	}
	if (Targets.IsEmpty() || !AssistActorClass)
	{
		return RejectAssistRequest(Targets.IsEmpty()
			? NSLOCTEXT("CompanionAssist", "NoTargets", "No live enemy target")
			: NSLOCTEXT("CompanionAssist", "MissingClass", "Companion assist is not configured"));
	}

	const FVector SpawnLocation = Requester->GetActorLocation()
		+ Requester->GetActorTransform().TransformVectorNoScale(AssistSpawnOffset);
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.Instigator = Requester;
	SpawnParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACompanionAssistActor* Assist = GetWorld()->SpawnActor<ACompanionAssistActor>(
		AssistActorClass, SpawnLocation, Requester->GetActorRotation(), SpawnParameters);
	if (!Assist)
	{
		return RejectAssistRequest(NSLOCTEXT(
			"CompanionAssist", "SpawnFailed", "Companion assist failed to appear"));
	}

	Assist->OnAssistFinished.AddUniqueDynamic(
		this, &ADemonLordCompanionDirector::HandleAssistFinished);
	if (!Assist->ActivateAssist(Requester, Targets))
	{
		Assist->OnAssistFinished.RemoveAll(this);
		Assist->Destroy();
		return RejectAssistRequest(NSLOCTEXT(
			"CompanionAssist", "TargetsExpired", "Enemy target is no longer valid"));
	}

	ActiveAssist = Assist;
	if (!CompanionSubsystem->CommitAssistCost())
	{
		Assist->OnAssistFinished.RemoveAll(this);
		ActiveAssist.Reset();
		Assist->Destroy();
		return RejectAssistRequest(NSLOCTEXT(
			"CompanionAssist", "SaveFailed", "Could not save companion progress"));
	}
	return true;
}

bool ADemonLordCompanionDirector::IsInsideAssistViewport(
	const AActor* Candidate,
	APlayerController* PlayerController) const
{
	if (!IsValid(Candidate) || !IsValid(PlayerController))
	{
		return false;
	}

	int32 ViewportWidth = 0;
	int32 ViewportHeight = 0;
	PlayerController->GetViewportSize(ViewportWidth, ViewportHeight);
	if (ViewportWidth <= 0 || ViewportHeight <= 0)
	{
		return false;
	}

	FVector BoundsOrigin;
	FVector BoundsExtent;
	Candidate->GetActorBounds(true, BoundsOrigin, BoundsExtent);

	FVector2D ScreenPosition;
	if (!PlayerController->ProjectWorldLocationToScreen(BoundsOrigin, ScreenPosition))
	{
		return false;
	}

	const float MarginFraction = FMath::Clamp(AssistViewportMarginFraction, 0.0f, 0.25f);
	const float HorizontalMargin = static_cast<float>(ViewportWidth) * MarginFraction;
	const float VerticalMargin = static_cast<float>(ViewportHeight) * MarginFraction;
	return ScreenPosition.X >= -HorizontalMargin
		&& ScreenPosition.X <= static_cast<float>(ViewportWidth) + HorizontalMargin
		&& ScreenPosition.Y >= -VerticalMargin
		&& ScreenPosition.Y <= static_cast<float>(ViewportHeight) + VerticalMargin;
}

bool ADemonLordCompanionDirector::RejectAssistRequest(const FText& Reason)
{
	OnAssistRequestRejected.Broadcast(Reason);
	return false;
}

float ADemonLordCompanionDirector::TryAddHeart(const float Amount, const FName Source)
{
	if (!CompanionSubsystem)
	{
		return 0.0f;
	}

	// RebellionPending is deliberately latched. Once patience reaches zero,
	// a gift cannot cancel the promised checkpoint duel.
	return CompanionSubsystem->TryAddHeart(Amount, Source, false);
}

void ADemonLordCompanionDirector::NotifyCheckpointReached(const FTransform& ReturnTransform)
{
	PendingReturnTransform = ReturnTransform;
	if (ASideScrollingPlayerController* Controller =
		Cast<ASideScrollingPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		Controller->SetRespawnTransform(ReturnTransform);
	}

	if (!CompanionSubsystem
		|| CompanionSubsystem->GetSnapshot().State != ECompanionBondState::RebellionPending
		|| (FlowState != ECompanionRebellionFlowState::Idle
			&& FlowState != ECompanionRebellionFlowState::Preloaded))
	{
		return;
	}

	if (ActiveAssist.IsValid())
	{
		FlowState = ECompanionRebellionFlowState::WaitingForAssist;
		return;
	}
	BeginRebellionTransition();
}

void ADemonLordCompanionDirector::RegisterGiftPickup(ACompanionGiftPickup* Pickup)
{
	if (IsValid(Pickup))
	{
		Pickup->OnGiftRequested.AddUniqueDynamic(
			this, &ADemonLordCompanionDirector::HandleGiftRequested);
	}
}

void ADemonLordCompanionDirector::UnregisterGiftPickup(ACompanionGiftPickup* Pickup)
{
	if (IsValid(Pickup))
	{
		Pickup->OnGiftRequested.RemoveAll(this);
	}
}

void ADemonLordCompanionDirector::RegisterRebellionArena(ACompanionRebellionArena* Arena)
{
	if (!IsValid(Arena))
	{
		return;
	}
	if (ActiveArena.IsValid() && ActiveArena.Get() != Arena)
	{
		UE_LOG(LogOpenMetroidvania, Warning,
			TEXT("Multiple Companion Rebellion Arenas registered; using %s."), *Arena->GetName());
	}

	ActiveArena = Arena;
	if (ASideScrollingBossEncounter* Encounter = Arena->GetBossEncounter())
	{
		Encounter->OnEncounterResolved.AddUniqueDynamic(
			this, &ADemonLordCompanionDirector::HandleArenaEncounterResolved);
	}
	if (FlowState == ECompanionRebellionFlowState::Activating)
	{
		StartRegisteredArena();
	}
}

void ADemonLordCompanionDirector::UnregisterRebellionArena(ACompanionRebellionArena* Arena)
{
	const bool bWasActiveArena = ActiveArena.Get() == Arena;
	if (IsValid(Arena) && Arena->GetBossEncounter())
	{
		Arena->GetBossEncounter()->OnEncounterResolved.RemoveAll(this);
	}
	if (!bWasActiveArena)
	{
		return;
	}

	// Clear first: AbortArenaTransition unloads the Data Layer and can synchronously
	// trigger another EndPlay/Unregister callback for this same arena.
	ActiveArena.Reset();
	const UWorld* World = GetWorld();
	const bool bArenaWasRequired =
		FlowState == ECompanionRebellionFlowState::Activating
		|| FlowState == ECompanionRebellionFlowState::Fighting;
	if (bArenaWasRequired && !bEndPlayInProgress && World && !World->bIsTearingDown)
	{
		AbortArenaTransition(TEXT("active arena unloaded unexpectedly"));
	}
}

void ADemonLordCompanionDirector::HandleCompanionSnapshotChanged(
	const FCompanionSnapshot Snapshot)
{
	if (StoryBossEncounter)
	{
		StoryBossEncounter->SetEncounterEnabled(
			Snapshot.State == ECompanionBondState::Locked);
	}
	SynchronizeArenaPreload(Snapshot);
}

void ADemonLordCompanionDirector::HandleAssistFinished(ACompanionAssistActor* AssistActor)
{
	if (IsValid(AssistActor))
	{
		AssistActor->OnAssistFinished.RemoveAll(this);
	}
	if (ActiveAssist.Get() == AssistActor)
	{
		ActiveAssist.Reset();
	}
	if (FlowState == ECompanionRebellionFlowState::WaitingForAssist)
	{
		BeginRebellionTransition();
	}
}

void ADemonLordCompanionDirector::HandleGiftRequested(
	ACompanionGiftPickup* Pickup,
	AActor* Collector,
	const float HeartAmount,
	const FName Source)
{
	const APawn* Pawn = Cast<APawn>(Collector);
	const bool bAccepted = Pawn && Pawn->IsPlayerControlled()
		&& TryAddHeart(HeartAmount, Source) > 0.0f;
	if (IsValid(Pickup))
	{
		Pickup->ResolveGiftRequest(bAccepted);
	}
}

void ADemonLordCompanionDirector::HandleStoryDefeatTransitionReady()
{
	if (bRecruitmentInProgress || !CompanionSubsystem
		|| CompanionSubsystem->GetSnapshot().State != ECompanionBondState::Locked)
	{
		return;
	}
	bRecruitmentInProgress = true;

	ASideScrollingPlayerController* Controller =
		Cast<ASideScrollingPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	if (!Controller)
	{
		UE_LOG(LogOpenMetroidvania, Error, TEXT("Recruitment could not find player controller zero."));
		bRecruitmentInProgress = false;
		return;
	}

	Controller->SetAutomaticRespawnEnabled(false);
	Controller->SetCinematicMode(true, true, true, true, true);
	if (StoryBossEncounter)
	{
		StoryBossEncounter->FinishEncounter(ESideScrollingBossEncounterResult::Aborted);
	}

	const FTransform SpawnTransform = PostBossSpawn->GetComponentTransform();
	ASideScrollingCharacter* NewCharacter = Controller->RespawnAtTransform(SpawnTransform);
	if (!NewCharacter)
	{
		UE_LOG(LogOpenMetroidvania, Error, TEXT("Recruitment could not respawn the player."));
		// The story defeat sequence is holding black at this point. Release it
		// before the common cleanup because the normal post-respawn release below
		// was never reached.
		FadeScreen(1.0f, 0.0f, FadeDuration, false);
		FinishRecruitment();
		return;
	}
	Controller->SetRespawnTransform(SpawnTransform);
	Controller->SetViewTarget(NewCharacter);
	if (!CompanionSubsystem->UnlockCompanion())
	{
		UE_LOG(LogOpenMetroidvania, Error,
			TEXT("Recruitment was not completed because companion progress could not be persisted."));
		FadeScreen(1.0f, 0.0f, FadeDuration, false);
		FinishRecruitment();
		return;
	}
	if (StoryBossEncounter)
	{
		StoryBossEncounter->SetEncounterEnabled(false);
	}
	FadeScreen(1.0f, 0.0f, FadeDuration, false);

	UDialogueSubsystem* Dialogue = GetGameInstance()
		? GetGameInstance()->GetSubsystem<UDialogueSubsystem>() : nullptr;
	if (!Dialogue)
	{
		FinishRecruitment();
		return;
	}
	Dialogue->OnDialogueEnded.AddUniqueDynamic(
		this, &ADemonLordCompanionDirector::HandleRecruitmentDialogueEnded);
	Dialogue->OnDialogueFailed.AddUniqueDynamic(
		this, &ADemonLordCompanionDirector::HandleRecruitmentDialogueFailed);
	if (!Dialogue->PlayFile(RecruitmentDialogueId))
	{
		FinishRecruitment();
	}
}

void ADemonLordCompanionDirector::HandleRecruitmentDialogueEnded(const FString DialogueId)
{
	if (DialogueId == RecruitmentDialogueId)
	{
		FinishRecruitment();
	}
}

void ADemonLordCompanionDirector::HandleRecruitmentDialogueFailed(
	const FString DialogueId, const FString ErrorMessage)
{
	if (DialogueId == RecruitmentDialogueId)
	{
		UE_LOG(LogOpenMetroidvania, Warning,
			TEXT("Recruitment dialogue failed open: %s"), *ErrorMessage);
		FinishRecruitment();
	}
}

void ADemonLordCompanionDirector::FinishRecruitment()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UDialogueSubsystem* Dialogue = GameInstance->GetSubsystem<UDialogueSubsystem>())
		{
			Dialogue->OnDialogueEnded.RemoveAll(this);
			Dialogue->OnDialogueFailed.RemoveAll(this);
		}
	}
	if (ASideScrollingPlayerController* Controller =
		Cast<ASideScrollingPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		ATeleportDestination* PostBossDestination = nullptr;
		bool bHasAmbiguousDestinations = false;
		for (TActorIterator<ATeleportDestination> It(GetWorld()); It; ++It)
		{
			if (!It->ActorHasTag(CompanionDirectorTags::PostBossTeleport))
			{
				continue;
			}

			if (PostBossDestination)
			{
				bHasAmbiguousDestinations = true;
				PostBossDestination = nullptr;
				break;
			}

			PostBossDestination = *It;
		}

		Controller->SetAutomaticRespawnEnabled(true);
		Controller->SetCinematicMode(false, true, true, true, true);
		if (APawn* Pawn = Controller->GetPawn())
		{
			Controller->SetViewTarget(Pawn);
			if (PostBossDestination
				&& !Pawn->TeleportTo(
					PostBossDestination->GetActorLocation(),
					PostBossDestination->GetActorRotation()))
			{
				UE_LOG(LogOpenMetroidvania, Error,
					TEXT("Post-boss teleport to '%s' was blocked."),
					*PostBossDestination->GetName());
			}
		}

		if (bHasAmbiguousDestinations)
		{
			UE_LOG(LogOpenMetroidvania, Error,
				TEXT("Post-boss teleport requires exactly one TeleportDestination tagged '%s', but multiple were found."),
				*CompanionDirectorTags::PostBossTeleport.ToString());
		}
		else if (!PostBossDestination)
		{
			UE_LOG(LogOpenMetroidvania, Warning,
				TEXT("Post-boss teleport skipped because no TeleportDestination is tagged '%s'."),
				*CompanionDirectorTags::PostBossTeleport.ToString());
		}
	}
	bRecruitmentInProgress = false;
}

void ADemonLordCompanionDirector::SynchronizeArenaPreload(
	const FCompanionSnapshot& Snapshot)
{
	if (Snapshot.State == ECompanionBondState::RebellionPending
		&& FlowState == ECompanionRebellionFlowState::Idle)
	{
		SetArenaDataLayerState(static_cast<uint8>(EDataLayerRuntimeState::Loaded));
		FlowState = ECompanionRebellionFlowState::Preloaded;
	}
	else if (Snapshot.State == ECompanionBondState::Allied
		&& FlowState == ECompanionRebellionFlowState::Preloaded)
	{
		SetArenaDataLayerState(static_cast<uint8>(EDataLayerRuntimeState::Unloaded));
		FlowState = ECompanionRebellionFlowState::Idle;
	}
}

void ADemonLordCompanionDirector::BeginRebellionTransition()
{
	if (!CompanionSubsystem
		|| CompanionSubsystem->GetSnapshot().State != ECompanionBondState::RebellionPending)
	{
		return;
	}

	FlowState = ECompanionRebellionFlowState::FadingOut;
	SetPlayerTransitionLocked(true);
	FadeScreen(0.0f, 1.0f, FadeDuration, true);
	GetWorldTimerManager().SetTimer(
		FlowTimer, this, &ADemonLordCompanionDirector::ActivateRebellionArena,
		FMath::Max(0.01f, FadeDuration), false);
}

void ADemonLordCompanionDirector::ActivateRebellionArena()
{
	FlowState = ECompanionRebellionFlowState::Activating;
	SetArenaDataLayerState(static_cast<uint8>(EDataLayerRuntimeState::Activated));
	ArenaActivationDeadline = FPlatformTime::Seconds() + FMath::Max(1.0f, ArenaActivationTimeout);

	if (ActiveArena.IsValid())
	{
		StartRegisteredArena();
		return;
	}
	GetWorldTimerManager().SetTimer(
		ArenaReadyPollTimer, this, &ADemonLordCompanionDirector::PollArenaReady,
		0.1f, true);
}

void ADemonLordCompanionDirector::PollArenaReady()
{
	if (ActiveArena.IsValid())
	{
		StartRegisteredArena();
	}
	else if (FPlatformTime::Seconds() >= ArenaActivationDeadline)
	{
		AbortArenaTransition(TEXT("arena registration timed out"));
	}
}

void ADemonLordCompanionDirector::StartRegisteredArena()
{
	if (FlowState != ECompanionRebellionFlowState::Activating || !ActiveArena.IsValid())
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(ArenaReadyPollTimer);

	ASideScrollingBossEncounter* Encounter = ActiveArena->GetBossEncounter();
	ASideScrollingPlayerController* Controller =
		Cast<ASideScrollingPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	ASideScrollingCharacter* Character = Controller
		? Cast<ASideScrollingCharacter>(Controller->GetPawn()) : nullptr;
	if (!Encounter || !Controller || !Character)
	{
		AbortArenaTransition(TEXT("arena is missing encounter, controller, or player"));
		return;
	}

	Controller->SetAutomaticRespawnEnabled(false);
	Controller->SetRespawnTransform(PendingReturnTransform);
	if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
	}
	Character->SetActorTransform(
		ActiveArena->GetPlayerSpawnTransform(), false, nullptr, ETeleportType::TeleportPhysics);
	if (UHealthComponent* Health = Character->GetHealthComponent())
	{
		Health->ResetHealth();
	}

	Encounter->OnEncounterResolved.AddUniqueDynamic(
		this, &ADemonLordCompanionDirector::HandleArenaEncounterResolved);
	Encounter->ConfigureEncounter(
		ESideScrollingBossEncounterMode::RebellionDuel,
		CompanionSubsystem->GetSnapshot().RebellionCount + 1);
	FlowState = ECompanionRebellionFlowState::Fighting;
	Encounter->StartEncounter();
	if (FlowState == ECompanionRebellionFlowState::Fighting)
	{
		SetPlayerTransitionLocked(false);
		FadeScreen(1.0f, 0.0f, FadeDuration, false);
	}
}

void ADemonLordCompanionDirector::HandleArenaEncounterResolved(
	const ESideScrollingBossEncounterResult Result)
{
	if (FlowState != ECompanionRebellionFlowState::Fighting)
	{
		return;
	}
	if (Result == ESideScrollingBossEncounterResult::Aborted)
	{
		AbortArenaTransition(TEXT("boss encounter aborted"));
		return;
	}

	const bool bPlayerLost = Result == ESideScrollingBossEncounterResult::PlayerLost;
	const bool bOutcomePersisted = bPlayerLost
		? CompanionSubsystem->ResolveRebellionLoss()
		: CompanionSubsystem->ResolveRebellionWin();
	if (!bOutcomePersisted)
	{
		AbortArenaTransition(TEXT("rebellion outcome could not be persisted"));
		return;
	}

	FlowState = ECompanionRebellionFlowState::Returning;
	bReturnRequiresRespawn = bPlayerLost;
	SetPlayerTransitionLocked(true);
	FadeScreen(0.0f, 1.0f, FadeDuration, true);
	GetWorldTimerManager().SetTimer(
		FlowTimer, this, &ADemonLordCompanionDirector::CompleteArenaReturn,
		FMath::Max(0.01f, FadeDuration), false);
}

void ADemonLordCompanionDirector::CompleteArenaReturn()
{
	ASideScrollingPlayerController* Controller =
		Cast<ASideScrollingPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	ASideScrollingCharacter* Character = Controller
		? Cast<ASideScrollingCharacter>(Controller->GetPawn()) : nullptr;
	if (Controller)
	{
		if (bReturnRequiresRespawn)
		{
			FlowState = ECompanionRebellionFlowState::Respawning;
			Character = Controller->RespawnAtTransform(PendingReturnTransform);
		}
		else if (Character)
		{
			if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
			{
				Movement->StopMovementImmediately();
			}
			Character->SetActorTransform(
				PendingReturnTransform, false, nullptr, ETeleportType::TeleportPhysics);
		}

		Controller->SetRespawnTransform(PendingReturnTransform);
		Controller->SetAutomaticRespawnEnabled(true);
		if (Character)
		{
			Controller->SetViewTarget(Character);
		}
		Controller->SetCinematicMode(false, true, true, true, true);
	}

	if (ActiveArena.IsValid() && ActiveArena->GetBossEncounter())
	{
		ActiveArena->GetBossEncounter()->OnEncounterResolved.RemoveAll(this);
	}
	ActiveArena.Reset();
	SetArenaDataLayerState(static_cast<uint8>(EDataLayerRuntimeState::Unloaded));
	FlowState = ECompanionRebellionFlowState::Idle;
	bReturnRequiresRespawn = false;
	FadeScreen(1.0f, 0.0f, FadeDuration, false);
}

void ADemonLordCompanionDirector::AbortArenaTransition(const TCHAR* Reason)
{
	UE_LOG(LogOpenMetroidvania, Error,
		TEXT("Companion rebellion transition aborted: %s."), Reason);
	GetWorldTimerManager().ClearTimer(FlowTimer);
	GetWorldTimerManager().ClearTimer(ArenaReadyPollTimer);

	ASideScrollingPlayerController* Controller =
		Cast<ASideScrollingPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	if (Controller)
	{
		ASideScrollingCharacter* Character = Cast<ASideScrollingCharacter>(Controller->GetPawn());
		if (!Character || (Character->GetHealthComponent()
			&& !Character->GetHealthComponent()->IsAlive()))
		{
			Character = Controller->RespawnAtTransform(PendingReturnTransform);
		}
		else
		{
			Character->SetActorTransform(
				PendingReturnTransform, false, nullptr, ETeleportType::TeleportPhysics);
		}
		Controller->SetAutomaticRespawnEnabled(true);
		Controller->SetCinematicMode(false, true, true, true, true);
		if (Character)
		{
			Controller->SetViewTarget(Character);
		}
	}

	if (ActiveArena.IsValid() && ActiveArena->GetBossEncounter())
	{
		ActiveArena->GetBossEncounter()->OnEncounterResolved.RemoveAll(this);
	}
	ActiveArena.Reset();
	SetArenaDataLayerState(static_cast<uint8>(EDataLayerRuntimeState::Unloaded));
	FlowState = ECompanionRebellionFlowState::Idle;
	bReturnRequiresRespawn = false;
	FadeScreen(1.0f, 0.0f, FadeDuration, false);
}

void ADemonLordCompanionDirector::SetArenaDataLayerState(const uint8 RuntimeState)
{
	if (!RebellionArenaDataLayer)
	{
		return;
	}
	UDataLayerManager* DataLayerManager = UDataLayerManager::GetDataLayerManager(this);
	if (!DataLayerManager || !DataLayerManager->SetDataLayerRuntimeState(
		RebellionArenaDataLayer,
		static_cast<EDataLayerRuntimeState>(RuntimeState)))
	{
		UE_LOG(LogOpenMetroidvania, Warning,
			TEXT("Could not set rebellion Data Layer state to %d."), RuntimeState);
	}
}

void ADemonLordCompanionDirector::FadeScreen(
	const float FromAlpha,
	const float ToAlpha,
	const float Duration,
	const bool bHold)
{
	if (APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (Controller->PlayerCameraManager)
		{
			Controller->PlayerCameraManager->StartCameraFade(
				FromAlpha, ToAlpha, FMath::Max(0.0f, Duration),
				FLinearColor::Black, false, bHold);
		}
	}
}

void ADemonLordCompanionDirector::SetPlayerTransitionLocked(const bool bLocked)
{
	if (ASideScrollingPlayerController* Controller =
		Cast<ASideScrollingPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		Controller->SetCinematicMode(bLocked, true, true, true, true);
	}
}
