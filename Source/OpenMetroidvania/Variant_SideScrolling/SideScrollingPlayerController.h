// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInput/Public/InputAction.h"
#include "SideScrollingPlayerController.generated.h"

class ASideScrollingCharacter;
class UInputMappingContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnSideScrollingRespawnCompleted,
	ASideScrollingCharacter*, RespawnedCharacter);

/**
 *  A simple Side Scrolling Player Controller
 *  Manages input mappings
 *  Respawns the player pawn at the player start if it is destroyed
 */
UCLASS(abstract, Config="Game")
class ASideScrollingPlayerController : public APlayerController
{
	GENERATED_BODY()
	
protected:

	/** Input mapping context for this player */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** If true, the player will use UMG touch controls even if not playing on mobile platforms */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	/** Character class to respawn when the possessed pawn is destroyed */
	UPROPERTY(EditAnywhere, Category="Respawn")
	TSubclassOf<ASideScrollingCharacter> CharacterClass;

	/** Boss encounters can disable respawning while a cinematic defeat is pending. */
	bool bAutomaticRespawnEnabled = true;

public:

	/** Fired after a newly spawned character has been possessed successfully. */
	UPROPERTY(BlueprintAssignable, Category="Respawn")
	FOnSideScrollingRespawnCompleted OnRespawnCompleted;

	/** Enables or suppresses the template's automatic pawn respawn. */
	UFUNCTION(BlueprintCallable, Category="Respawn")
	void SetAutomaticRespawnEnabled(bool bEnabled) { bAutomaticRespawnEnabled = bEnabled; }

	UFUNCTION(BlueprintPure, Category="Respawn")
	bool IsAutomaticRespawnEnabled() const { return bAutomaticRespawnEnabled; }

	/** Sets the transform used by later automatic respawns. */
	UFUNCTION(BlueprintCallable, Category="Respawn")
	void SetRespawnTransform(const FTransform& NewRespawnTransform);

	UFUNCTION(BlueprintPure, Category="Respawn")
	bool HasRespawnTransform() const { return bHasRespawnTransform; }

	UFUNCTION(BlueprintPure, Category="Respawn")
	FTransform GetRespawnTransform() const { return RespawnTransform; }

	/** Immediately replaces the current pawn at this transform, even if auto-respawn is disabled. */
	UFUNCTION(BlueprintCallable, Category="Respawn")
	ASideScrollingCharacter* RespawnAtTransform(const FTransform& SpawnTransform);

protected:

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Initialize input bindings */
	virtual void SetupInputComponent() override;

	/** Pawn initialization */
	virtual void OnPossess(APawn* InPawn) override;

	/** Called if the possessed pawn is destroyed */
	UFUNCTION()
	void OnPawnDestroyed(AActor* DestroyedActor);

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;

private:
	bool FindDefaultRespawnTransform(FTransform& OutSpawnTransform) const;

	UPROPERTY(Transient)
	FTransform RespawnTransform = FTransform::Identity;

	bool bHasRespawnTransform = false;
	bool bRespawnInProgress = false;

};
