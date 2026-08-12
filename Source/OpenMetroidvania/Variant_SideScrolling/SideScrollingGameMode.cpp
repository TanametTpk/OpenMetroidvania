// Copyright Epic Games, Inc. All Rights Reserved.


#include "SideScrollingGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/UserWidget.h"
#include "SideScrollingUI.h"
#include "SideScrollingPickup.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "SideScrollingCharacter.h"
#include "HealthComponent.h"
#include "SideScrollingBossHUDWidget.h"
#include "UI/SideScrollingCompanionHUDWidget.h"
#include "Companion/DemonLordCompanionDirector.h"
#include "Companion/DemonLordCompanionSubsystem.h"

void ASideScrollingGameMode::BeginPlay()
{
	Super::BeginPlay();

	// create the game UI
	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	
	UserInterface = CreateWidget<USideScrollingUI>(OwningPlayer, UserInterfaceClass);
	if (UserInterface)
	{
		UserInterface->AddToPlayerScreen(0);
		UserInterface->SetPickupsVisible(false);
	}

	BossInterface = CreateWidget<USideScrollingBossHUDWidget>(OwningPlayer, USideScrollingBossHUDWidget::StaticClass());
	if (BossInterface)
	{
		BossInterface->AddToPlayerScreen(10);
		BossInterface->HideBoss();
	}

	CompanionInterface = CreateWidget<USideScrollingCompanionHUDWidget>(
		OwningPlayer, USideScrollingCompanionHUDWidget::StaticClass());
	if (CompanionInterface)
	{
		CompanionInterface->AddToPlayerScreen(9);
		CompanionInterface->HideCompanion();
	}

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		CompanionSubsystem = GameInstance->GetSubsystem<UDemonLordCompanionSubsystem>();
		if (CompanionSubsystem)
		{
			CompanionSubsystem->OnCompanionSnapshotChanged.AddUniqueDynamic(
				this, &ASideScrollingGameMode::HandleCompanionSnapshotChanged);
			HandleCompanionSnapshotChanged(CompanionSubsystem->GetSnapshot());
		}
	}

	CompanionDirector = ADemonLordCompanionDirector::FindForWorld(this);
	if (CompanionDirector)
	{
		CompanionDirector->OnAssistRequestRejected.AddUniqueDynamic(
			this, &ASideScrollingGameMode::HandleCompanionAssistRejected);
	}

	RegisterPrimaryPlayer(Cast<ASideScrollingCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)));

	// create each additional local player.
	// Player 0 will be created automatically as part of regular game init
	for (int32 i = 2; i <= NumberOfLocalPlayers; ++i)
	{
		UGameplayStatics::CreatePlayer(GetWorld(), -1, true);
	}
}

AActor* ASideScrollingGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	// build the current player tag
	FName PlayerTag = FName(*FString::Printf(TEXT("Player%d"), CurrentPlayerStartAssignment));

	// find all player starts with the matching player tag
	TArray<AActor*> PlayerStarts;

	UGameplayStatics::GetAllActorsOfClassWithTag(GetWorld(), APlayerStart::StaticClass(), PlayerTag, PlayerStarts);

	// increment the player start assignment index
	++CurrentPlayerStartAssignment;

	// if no PlayerStarts were found, default to all PlayerStarts instead
	if (PlayerStarts.IsEmpty())
	{
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), PlayerStarts);
	}

	// have we found at least one PlayerStart?
	if (!PlayerStarts.IsEmpty())
	{
		return PlayerStarts[ FMath::RandRange(0, PlayerStarts.Num() - 1) ];
	}

	// no PlayerStarts in the level
	return nullptr;
}

void ASideScrollingGameMode::ProcessPickup()
{
	// increment the pickups counter
	++PickupsCollected;

	if (UserInterface)
	{
		// if this is the first pickup we collect, show the UI
		if (PickupsCollected == 1)
		{
			UserInterface->SetPickupsVisible(true);
		}

		// update the pickups counter on the UI
		UserInterface->UpdatePickups(PickupsCollected);
	}
	
}

void ASideScrollingGameMode::RegisterPrimaryPlayer(ASideScrollingCharacter* Character)
{
	if (PrimaryPlayerHealth)
	{
		PrimaryPlayerHealth->OnHealthChanged.RemoveAll(this);
	}

	PrimaryPlayerHealth = Character ? Character->GetHealthComponent() : nullptr;
	if (PrimaryPlayerHealth)
	{
		PrimaryPlayerHealth->OnHealthChanged.AddDynamic(this, &ASideScrollingGameMode::HandlePrimaryPlayerHealthChanged);
		HandlePrimaryPlayerHealthChanged(PrimaryPlayerHealth->GetCurrentHealth(), PrimaryPlayerHealth->GetMaxHealth());
	}
}

void ASideScrollingGameMode::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	if (PrimaryPlayerHealth)
	{
		PrimaryPlayerHealth->OnHealthChanged.RemoveAll(this);
	}
	if (BossHealth)
	{
		BossHealth->OnHealthChanged.RemoveAll(this);
	}
	if (CompanionSubsystem)
	{
		CompanionSubsystem->OnCompanionSnapshotChanged.RemoveAll(this);
	}
	if (CompanionDirector)
	{
		CompanionDirector->OnAssistRequestRejected.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void ASideScrollingGameMode::HandlePrimaryPlayerHealthChanged(float CurrentHealth, float MaxHealth)
{
	if (UserInterface)
	{
		UserInterface->UpdateHealth(CurrentHealth, MaxHealth);
	}
}

void ASideScrollingGameMode::RegisterBossHealth(UHealthComponent* HealthComponent, FText BossName)
{
	if (BossHealth)
	{
		BossHealth->OnHealthChanged.RemoveAll(this);
	}

	BossHealth = HealthComponent;
	if (BossHealth)
	{
		BossHealth->OnHealthChanged.AddDynamic(this, &ASideScrollingGameMode::HandleBossHealthChanged);
		if (BossInterface)
		{
			BossInterface->ShowBoss(BossName, BossHealth->GetCurrentHealth(), BossHealth->GetMaxHealth());
		}
	}
}

void ASideScrollingGameMode::ClearBossHealth()
{
	if (BossHealth)
	{
		BossHealth->OnHealthChanged.RemoveAll(this);
		BossHealth = nullptr;
	}
	if (BossInterface)
	{
		BossInterface->HideBoss();
	}
}

void ASideScrollingGameMode::HandleBossHealthChanged(float CurrentHealth, float MaxHealth)
{
	if (BossInterface)
	{
		BossInterface->UpdateBossHealth(CurrentHealth, MaxHealth);
	}
}

void ASideScrollingGameMode::HandleCompanionSnapshotChanged(FCompanionSnapshot Snapshot)
{
	if (!CompanionInterface)
	{
		return;
	}

	ESideScrollingCompanionHUDState HUDState = ESideScrollingCompanionHUDState::Locked;
	switch (Snapshot.State)
	{
	case ECompanionBondState::Allied:
		HUDState = ESideScrollingCompanionHUDState::Allied;
		break;

	case ECompanionBondState::RebellionPending:
		HUDState = ESideScrollingCompanionHUDState::RebellionPending;
		break;

	case ECompanionBondState::Lost:
		HUDState = ESideScrollingCompanionHUDState::Lost;
		break;

	case ECompanionBondState::Locked:
	default:
		CompanionInterface->HideCompanion();
		return;
	}

	CompanionInterface->SetCompanionSnapshot(HUDState, Snapshot.Heart, Snapshot.MaxHeart);
}

void ASideScrollingGameMode::HandleCompanionAssistRejected(const FText Reason)
{
	if (CompanionInterface)
	{
		CompanionInterface->ShowAssistRejected(Reason);
	}
}
