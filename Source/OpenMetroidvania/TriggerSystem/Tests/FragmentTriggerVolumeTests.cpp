#if WITH_DEV_AUTOMATION_TESTS

#include "TriggerSystem/FragmentBeginPlayEvent.h"
#include "TriggerSystem/FragmentEventActor.h"
#include "TriggerSystem/FragmentTriggerVolume.h"
#include "TriggerSystem/TeleportDestination.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Components/SceneComponent.h"
#include "HealthComponent.h"
#include "Misc/AutomationTest.h"
#include "TimerManager.h"
#include "TriggerSystem/Fragments/DialogueTriggerFragment.h"
#include "TriggerSystem/Fragments/InvokeTriggerReceiverFragment.h"
#include "TriggerSystem/Fragments/TeleportTriggerFragment.h"
#include "TriggerSystem/Fragments/WaitTriggerFragment.h"
#include "Variant_SideScrolling/Combat/Boss/SideScrollingBossEncounter.h"

namespace FragmentTriggerVolumeTests
{
	UWorld* CreateTestWorld()
	{
		const FName WorldName = MakeUniqueObjectName(
			nullptr,
			UWorld::StaticClass(),
			TEXT("FragmentTriggerTestWorld"),
			EUniqueObjectNameOptions::GloballyUnique);
		FWorldContext& WorldContext = GEngine->CreateNewWorldContext(EWorldType::Game);
		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, WorldName, GetTransientPackage());
		World->AddToRoot();
		WorldContext.SetCurrentWorld(World);
		World->InitializeActorsForPlay(FURL());
		return World;
	}

	void DestroyTestWorld(UWorld* World)
	{
		if (!World)
		{
			return;
		}

		if (World->AreActorsInitialized())
		{
			for (AActor* Actor : FActorRange(World))
			{
				if (Actor)
				{
					Actor->RouteEndPlay(EEndPlayReason::LevelTransition);
				}
			}
		}

		GEngine->ShutdownWorldNetDriver(World);
		World->DestroyWorld(true);
		World->SetPhysicsScene(nullptr);
		GEngine->DestroyWorldContext(World);
		World->RemoveFromRoot();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFragmentTriggerVolumeExecutionTest,
	"OpenMetroidvania.TriggerSystem.Volume.Execution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFragmentTriggerVolumeExecutionTest::RunTest(const FString& Parameters)
{
	using namespace FragmentTriggerVolumeTests;

	UWorld* World = CreateTestWorld();
	if (!TestNotNull(TEXT("Test world is created"), World))
	{
		return false;
	}

	APlayerController* PlayerController = World->SpawnActor<APlayerController>();
	APawn* PlayerPawn = World->SpawnActor<APawn>();
	APawn* UncontrolledPawn = World->SpawnActor<APawn>();
	AFragmentTriggerVolume* Volume = World->SpawnActor<AFragmentTriggerVolume>();
	APlayerState* PlayerState = World->SpawnActor<APlayerState>();
	if (!PlayerController || !PlayerPawn || !UncontrolledPawn || !Volume || !PlayerState)
	{
		AddError(TEXT("Required test actors could not be spawned."));
		DestroyTestWorld(World);
		return false;
	}
	// UE 5.8 identifies player-controlled pawns through their non-bot PlayerState.
	PlayerController->SetPlayerState(PlayerState);
	PlayerPawn->PossessedBy(PlayerController);
	TestTrue(TEXT("The test pawn is player controlled"), PlayerPawn->IsPlayerControlled());

	AFragmentEventActor* ManualEvent = World->SpawnActor<AFragmentEventActor>();
	if (!ManualEvent)
	{
		AddError(TEXT("The manual fragment event could not be spawned."));
		DestroyTestWorld(World);
		return false;
	}
	TestFalse(TEXT("An uncontrolled pawn cannot start a manual event"),
		ManualEvent->TryStartEvent(UncontrolledPawn));
	TestTrue(TEXT("A placeable base event can be started manually"),
		ManualEvent->TryStartEvent(PlayerPawn));
	TestTrue(TEXT("The manual event records its trigger"), ManualEvent->HasTriggered());

	TestFalse(TEXT("An uncontrolled pawn cannot trigger the volume"), Volume->TryTrigger(UncontrolledPawn));
	TestTrue(TEXT("A player-controlled pawn triggers an empty volume"), Volume->TryTrigger(PlayerPawn));
	TestFalse(TEXT("An empty fragment list completes immediately"), Volume->IsRunning());
	TestTrue(TEXT("The one-shot volume records its trigger"), Volume->HasTriggered());
	TestFalse(TEXT("A one-shot volume rejects a second run"), Volume->TryTrigger(PlayerPawn));

	AFragmentTriggerVolume* RepeatVolume = World->SpawnActor<AFragmentTriggerVolume>();
	RepeatVolume->bTriggerOnce = false;
	TestTrue(TEXT("A repeatable volume accepts its first run"), RepeatVolume->TryTrigger(PlayerPawn));
	TestTrue(TEXT("A repeatable volume accepts a later run"), RepeatVolume->TryTrigger(PlayerPawn));

	AFragmentTriggerVolume* OrderedVolume = World->SpawnActor<AFragmentTriggerVolume>();
	UWaitTriggerFragment* ImmediateWait = NewObject<UWaitTriggerFragment>(OrderedVolume);
	ImmediateWait->SetDurationSeconds(0.0f);
	UDialogueTriggerFragment* InvalidDialogue = NewObject<UDialogueTriggerFragment>(OrderedVolume);
	UWaitTriggerFragment* PendingWait = NewObject<UWaitTriggerFragment>(OrderedVolume);
	PendingWait->SetDurationSeconds(60.0f);
	OrderedVolume->Fragments = {ImmediateWait, InvalidDialogue, PendingWait};

	AddExpectedError(TEXT("Dialogue File Id cannot be empty"), EAutomationExpectedErrorFlags::Contains, 1);
	TestTrue(TEXT("The ordered volume starts"), OrderedVolume->TryTrigger(PlayerPawn));
	TestTrue(TEXT("Immediate success and failure advance to the pending fragment"), OrderedVolume->IsRunning());
	TestEqual(TEXT("Execution remains on the pending fragment"), OrderedVolume->CurrentFragmentIndex, 2);
	TestTrue(TEXT("The pending fragment remains active"), PendingWait->IsExecuting());
	TestEqual(TEXT("The fragment context identifies its generic event source"),
		PendingWait->GetExecutionContext().EventActor.Get(),
		static_cast<AFragmentEventActor*>(OrderedVolume));
	TestFalse(TEXT("A running volume ignores re-entry"), OrderedVolume->TryTrigger(PlayerPawn));

	PendingWait->Cancel();
	TestFalse(TEXT("Cancelling the active fragment ends the run"), OrderedVolume->IsRunning());

	AFragmentTriggerVolume* MissingReceiverVolume = World->SpawnActor<AFragmentTriggerVolume>();
	UInvokeTriggerReceiverFragment* MissingReceiver =
		NewObject<UInvokeTriggerReceiverFragment>(MissingReceiverVolume);
	MissingReceiverVolume->Fragments = {MissingReceiver};
	AddExpectedError(
		TEXT("Trigger receiver target is not set or is no longer valid"),
		EAutomationExpectedErrorFlags::Contains,
		1);
	TestTrue(TEXT("A missing receiver still starts the volume"),
		MissingReceiverVolume->TryTrigger(PlayerPawn));
	TestFalse(TEXT("A missing receiver fails synchronously and finishes the run"),
		MissingReceiverVolume->IsRunning());

	AFragmentTriggerVolume* IncompatibleReceiverVolume = World->SpawnActor<AFragmentTriggerVolume>();
	UInvokeTriggerReceiverFragment* IncompatibleReceiver =
		NewObject<UInvokeTriggerReceiverFragment>(IncompatibleReceiverVolume);
	IncompatibleReceiver->SetTargetActor(UncontrolledPawn);
	IncompatibleReceiverVolume->Fragments = {IncompatibleReceiver};
	AddExpectedError(
		TEXT("does not implement the trigger receiver interface"),
		EAutomationExpectedErrorFlags::Contains,
		1);
	TestTrue(TEXT("An incompatible receiver still starts the volume"),
		IncompatibleReceiverVolume->TryTrigger(PlayerPawn));
	TestFalse(TEXT("An incompatible receiver fails synchronously and finishes the run"),
		IncompatibleReceiverVolume->IsRunning());

	ASideScrollingBossEncounter* BossEncounter = World->SpawnActor<ASideScrollingBossEncounter>();
	AFragmentTriggerVolume* BossReceiverVolume = World->SpawnActor<AFragmentTriggerVolume>();
	UHealthComponent* BossPlayerHealth = NewObject<UHealthComponent>(PlayerPawn);
	if (!BossEncounter || !BossReceiverVolume || !BossPlayerHealth)
	{
		AddError(TEXT("Boss receiver test actors could not be spawned."));
		DestroyTestWorld(World);
		return false;
	}

	BossPlayerHealth->SetTeam(ECombatTeam::Player);
	PlayerPawn->AddInstanceComponent(BossPlayerHealth);
	BossPlayerHealth->RegisterComponent();

	UInvokeTriggerReceiverFragment* BossReceiver =
		NewObject<UInvokeTriggerReceiverFragment>(BossReceiverVolume);
	BossReceiver->SetTargetActor(BossEncounter);
	BossReceiverVolume->Fragments = {BossReceiver};
	TestTrue(TEXT("The receiver volume starts for the boss player"),
		BossReceiverVolume->TryTrigger(PlayerPawn));
	TestFalse(TEXT("Receiver dispatch completes synchronously"), BossReceiverVolume->IsRunning());
	TestEqual(TEXT("The receiver forwards the actual triggering pawn"),
		BossEncounter->GetPlayerPawn(), PlayerPawn);
	TestEqual(TEXT("The boss receiver starts the intro state"),
		BossEncounter->GetEncounterState(), ESideScrollingBossEncounterState::Intro);

	ATeleportDestination* TeleportDestination = World->SpawnActor<ATeleportDestination>();
	AFragmentTriggerVolume* TeleportVolume = World->SpawnActor<AFragmentTriggerVolume>();
	if (!TeleportDestination || !TeleportVolume)
	{
		AddError(TEXT("Teleport test actors could not be spawned."));
		DestroyTestWorld(World);
		return false;
	}

	const FVector DestinationLocation(1234.0f, -250.0f, 375.0f);
	const FRotator DestinationRotation(0.0f, 90.0f, 0.0f);
	TeleportDestination->SetActorLocationAndRotation(DestinationLocation, DestinationRotation);

	USceneComponent* PlayerRoot = NewObject<USceneComponent>(PlayerPawn);
	PlayerPawn->SetRootComponent(PlayerRoot);
	PlayerPawn->AddInstanceComponent(PlayerRoot);
	PlayerRoot->RegisterComponent();

	UTeleportTriggerFragment* TeleportFragment =
		NewObject<UTeleportTriggerFragment>(TeleportVolume);
	TeleportFragment->SetDestination(TeleportDestination);
	TeleportVolume->Fragments = {TeleportFragment};

	TestTrue(TEXT("A volume containing a teleport fragment starts"),
		TeleportVolume->TryTrigger(PlayerPawn));
	TestFalse(TEXT("Teleport completes synchronously"), TeleportVolume->IsRunning());
	TestTrue(TEXT("The fragment moves the player to the selected marker"),
		PlayerPawn->GetActorLocation().Equals(DestinationLocation));
	TestTrue(TEXT("The fragment applies the marker rotation"),
		PlayerPawn->GetActorRotation().Equals(DestinationRotation));

	DestroyTestWorld(World);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFragmentBeginPlayEventExecutionTest,
	"OpenMetroidvania.TriggerSystem.BeginPlayEvent.Execution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFragmentBeginPlayEventExecutionTest::RunTest(const FString& Parameters)
{
	using namespace FragmentTriggerVolumeTests;

	UWorld* World = CreateTestWorld();
	if (!TestNotNull(TEXT("Test world is created"), World))
	{
		return false;
	}

	AFragmentBeginPlayEvent* WaitingEvent = World->SpawnActor<AFragmentBeginPlayEvent>();
	if (!WaitingEvent)
	{
		AddError(TEXT("The waiting Begin Play event could not be spawned."));
		DestroyTestWorld(World);
		return false;
	}

	WaitingEvent->DispatchBeginPlay();
	World->Tick(LEVELTICK_All, 0.0f);
	TestFalse(TEXT("The event does not trigger before player zero is ready"), WaitingEvent->HasTriggered());
	TestTrue(TEXT("The event keeps waiting for player zero"),
		World->GetTimerManager().IsTimerActive(WaitingEvent->PlayerWaitTimerHandle));

	WaitingEvent->RouteEndPlay(EEndPlayReason::Destroyed);
	TestFalse(TEXT("EndPlay clears the player wait timer"),
		World->GetTimerManager().TimerExists(WaitingEvent->PlayerWaitTimerHandle));

	APlayerController* PlayerController = World->SpawnActor<APlayerController>();
	APawn* PlayerPawn = World->SpawnActor<APawn>();
	APlayerState* PlayerState = World->SpawnActor<APlayerState>();
	AFragmentBeginPlayEvent* ReadyEvent = World->SpawnActor<AFragmentBeginPlayEvent>();
	if (!PlayerController || !PlayerPawn || !PlayerState || !ReadyEvent)
	{
		AddError(TEXT("Required Begin Play event test actors could not be spawned."));
		DestroyTestWorld(World);
		return false;
	}

	PlayerController->SetPlayerState(PlayerState);
	PlayerPawn->PossessedBy(PlayerController);
	ReadyEvent->TryStartForPlayerPawn(PlayerPawn);
	TestTrue(TEXT("The Begin Play event starts when player zero is ready"), ReadyEvent->HasTriggered());
	TestFalse(TEXT("An empty Begin Play event completes immediately"), ReadyEvent->IsRunning());
	TestFalse(TEXT("The player wait timer stops after activation"),
		World->GetTimerManager().TimerExists(ReadyEvent->PlayerWaitTimerHandle));

	DestroyTestWorld(World);
	return true;
}

#endif
