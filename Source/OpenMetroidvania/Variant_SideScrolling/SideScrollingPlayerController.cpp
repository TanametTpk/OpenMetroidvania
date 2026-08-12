// Copyright Epic Games, Inc. All Rights Reserved.


#include "SideScrollingPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "SideScrollingCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Blueprint/UserWidget.h"
#include "OpenMetroidvania.h"
#include "Widgets/Input/SVirtualJoystick.h"
#include "SideScrollingGameMode.h"

void ASideScrollingPlayerController::BeginPlay()
{
	Super::BeginPlay();
}

void ASideScrollingPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// add the input mapping context
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}
	}

	// only spawn touch controls on local player controllers
	if (IsLocalPlayerController() && ShouldUseTouchControls())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogOpenMetroidvania, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void ASideScrollingPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (!IsValid(InPawn))
	{
		return;
	}

	// subscribe to the pawn's OnDestroyed delegate
	InPawn->OnDestroyed.AddUniqueDynamic(this, &ASideScrollingPlayerController::OnPawnDestroyed);
	if (!CharacterClass)
	{
		CharacterClass = InPawn->GetClass();
	}

	if (this == UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		if (ASideScrollingGameMode* GameMode = Cast<ASideScrollingGameMode>(GetWorld()->GetAuthGameMode()))
		{
			GameMode->RegisterPrimaryPlayer(Cast<ASideScrollingCharacter>(InPawn));
		}
	}
}

void ASideScrollingPlayerController::OnPawnDestroyed(AActor* DestroyedActor)
{
	if (DestroyedActor)
	{
		DestroyedActor->OnDestroyed.RemoveDynamic(this, &ASideScrollingPlayerController::OnPawnDestroyed);
	}

	if (!bAutomaticRespawnEnabled || bRespawnInProgress)
	{
		return;
	}

	FTransform SpawnTransform;
	if (bHasRespawnTransform)
	{
		SpawnTransform = RespawnTransform;
	}
	else if (!FindDefaultRespawnTransform(SpawnTransform))
	{
		UE_LOG(LogOpenMetroidvania, Error,
			TEXT("%s could not find a PlayerStart for automatic respawn."), *GetName());
		return;
	}

	RespawnAtTransform(SpawnTransform);
}

void ASideScrollingPlayerController::SetRespawnTransform(const FTransform& NewRespawnTransform)
{
	if (NewRespawnTransform.ContainsNaN())
	{
		UE_LOG(LogOpenMetroidvania, Warning,
			TEXT("%s ignored a respawn transform containing invalid values."), *GetName());
		return;
	}

	RespawnTransform = NewRespawnTransform;
	bHasRespawnTransform = true;
}

ASideScrollingCharacter* ASideScrollingPlayerController::RespawnAtTransform(
	const FTransform& SpawnTransform)
{
	if (bRespawnInProgress || !GetWorld() || SpawnTransform.ContainsNaN())
	{
		return nullptr;
	}

	TSubclassOf<ASideScrollingCharacter> RespawnClass = CharacterClass;
	if (!RespawnClass)
	{
		if (ASideScrollingCharacter* ExistingCharacter = Cast<ASideScrollingCharacter>(GetPawn()))
		{
			RespawnClass = ExistingCharacter->GetClass();
		}
	}
	if (!RespawnClass)
	{
		UE_LOG(LogOpenMetroidvania, Error,
			TEXT("%s has no CharacterClass configured for respawn."), *GetName());
		return nullptr;
	}

	bRespawnInProgress = true;
	SetRespawnTransform(SpawnTransform);

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ASideScrollingCharacter* RespawnedCharacter = GetWorld()->SpawnActor<ASideScrollingCharacter>(
		RespawnClass, SpawnTransform, SpawnParameters);
	if (!RespawnedCharacter)
	{
		bRespawnInProgress = false;
		UE_LOG(LogOpenMetroidvania, Error,
			TEXT("%s failed to spawn %s at the requested respawn transform."),
			*GetName(), *GetNameSafe(RespawnClass.Get()));
		return nullptr;
	}

	APawn* PreviousPawn = GetPawn();
	if (PreviousPawn && PreviousPawn != RespawnedCharacter)
	{
		PreviousPawn->OnDestroyed.RemoveDynamic(
			this, &ASideScrollingPlayerController::OnPawnDestroyed);
	}

	Possess(RespawnedCharacter);
	if (GetPawn() != RespawnedCharacter)
	{
		RespawnedCharacter->Destroy();
		bRespawnInProgress = false;
		UE_LOG(LogOpenMetroidvania, Error,
			TEXT("%s spawned a respawn pawn but could not possess it."), *GetName());
		return nullptr;
	}

	if (IsValid(PreviousPawn) && PreviousPawn != RespawnedCharacter)
	{
		PreviousPawn->Destroy();
	}

	bRespawnInProgress = false;
	OnRespawnCompleted.Broadcast(RespawnedCharacter);
	return RespawnedCharacter;
}

bool ASideScrollingPlayerController::FindDefaultRespawnTransform(
	FTransform& OutSpawnTransform) const
{
	TArray<AActor*> ActorList;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), ActorList);
	if (ActorList.IsEmpty() || !IsValid(ActorList[0]))
	{
		return false;
	}

	OutSpawnTransform = ActorList[0]->GetActorTransform();
	return true;
}

bool ASideScrollingPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}
