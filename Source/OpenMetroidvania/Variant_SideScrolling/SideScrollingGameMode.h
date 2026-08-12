// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Companion/CompanionTypes.h"
#include "GameFramework/GameModeBase.h"
#include "SideScrollingGameMode.generated.h"

class USideScrollingUI;
class ASideScrollingCharacter;
class UHealthComponent;
class USideScrollingBossHUDWidget;
class USideScrollingCompanionHUDWidget;
class UDemonLordCompanionSubsystem;
class ADemonLordCompanionDirector;

/**
 *  Simple Side Scrolling Game Mode
 *  Spawns and manages the game UI
 *  Counts pickups collected by the player
 */
UCLASS(abstract)
class ASideScrollingGameMode : public AGameModeBase
{
	GENERATED_BODY()
	
protected:

	/** Class of UI widget to spawn when the game starts */
	UPROPERTY(EditAnywhere, Category="UI")
	TSubclassOf<USideScrollingUI> UserInterfaceClass;

	/** User interface widget for the game */
	UPROPERTY(BlueprintReadOnly, Category="UI")
	TObjectPtr<USideScrollingUI> UserInterface;

	UPROPERTY()
	TObjectPtr<UHealthComponent> PrimaryPlayerHealth;

	UPROPERTY()
	TObjectPtr<UHealthComponent> BossHealth;

	UPROPERTY()
	TObjectPtr<USideScrollingBossHUDWidget> BossInterface;

	UPROPERTY()
	TObjectPtr<USideScrollingCompanionHUDWidget> CompanionInterface;

	UPROPERTY()
	TObjectPtr<UDemonLordCompanionSubsystem> CompanionSubsystem;

	UPROPERTY()
	TObjectPtr<ADemonLordCompanionDirector> CompanionDirector;

	/** Number of pickups collected by the player */
	UPROPERTY(BlueprintReadOnly, Category="Pickups")
	int32 PickupsCollected = 0;

protected:

	/** Initialization */
	virtual void BeginPlay() override;

	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** Assigns a PlayerStart to a specific player */
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

protected:

	/** Determines how many local players should be spawned on game start */
	UPROPERTY(EditDefaultsOnly, Category="Local Multiplayer", meta = (ClampMin = 1, ClampMax = 4))
	int32 NumberOfLocalPlayers = 1;

	/** Used to assign players to different PlayerStarts in the level */
	int32 CurrentPlayerStartAssignment = 0;

public:

	/** Receives an interaction event from another actor */
	virtual void ProcessPickup();

	/** Rebinds the HUD to player zero after initial possession or respawn */
	void RegisterPrimaryPlayer(ASideScrollingCharacter* Character);

	UFUNCTION(BlueprintCallable, Category="UI|Boss")
	void RegisterBossHealth(UHealthComponent* HealthComponent, FText BossName);

	UFUNCTION(BlueprintCallable, Category="UI|Boss")
	void ClearBossHealth();

protected:
	UFUNCTION()
	void HandlePrimaryPlayerHealthChanged(float CurrentHealth, float MaxHealth);

	UFUNCTION()
	void HandleBossHealthChanged(float CurrentHealth, float MaxHealth);

	UFUNCTION()
	void HandleCompanionSnapshotChanged(FCompanionSnapshot Snapshot);

	UFUNCTION()
	void HandleCompanionAssistRejected(FText Reason);
};
