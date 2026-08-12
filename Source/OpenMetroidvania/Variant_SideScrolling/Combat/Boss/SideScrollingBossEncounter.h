// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CombatTypes.h"
#include "GameFramework/Actor.h"
#include "TriggerSystem/TriggerReceiver.h"
#include "SideScrollingBossEncounter.generated.h"

class ASideScrollingBossCube;
class ASideScrollingBossLaser;
class ASideScrollingBossPlatform;
class ASideScrollingBossPresentation;
class ASideScrollingBossProjectile;
class UBoxComponent;
class UCameraComponent;
class UHealthComponent;
class UMaterialInterface;
class USceneComponent;
class USideScrollingBossState;
class UStaticMeshComponent;
struct FSideScrollingBossLaserSpec;

UENUM(BlueprintType)
enum class ESideScrollingBossEncounterState : uint8
{
	Dormant,
	Intro,
	Attacking,
	Exhausted,
	Finale,
	Defeat
};

UENUM(BlueprintType)
enum class ESideScrollingBossPattern : uint8
{
	None,
	FanVolley,
	VerticalLanes,
	HorizontalPlatforms,
	Crossfire,
	Sweep
};

/** Selects whether the encounter runs the original story execution or a winnable duel. */
UENUM(BlueprintType)
enum class ESideScrollingBossEncounterMode : uint8
{
	StoryForcedLoss,
	RebellionDuel
};

/** Terminal result emitted by a configured encounter. */
UENUM(BlueprintType)
enum class ESideScrollingBossEncounterResult : uint8
{
	PlayerWon,
	PlayerLost,
	Aborted
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBossDefeatTransitionReady);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnSideScrollingBossEncounterResolved,
	ESideScrollingBossEncounterResult, Result);

/**
 * Demon Lord encounter context. Concrete State objects own attack sequencing;
 * this actor owns shared arena actors and transition services. A separately placed
 * presentation actor owns the Demon Lord, chair, throne camera, and visual responses.
 */
UCLASS()
class OPENMETROIDVANIA_API ASideScrollingBossEncounter : public AActor, public ITriggerReceiver
{
	GENERATED_BODY()

public:
	ASideScrollingBossEncounter();

	UPROPERTY(BlueprintAssignable, Category="Boss|Events")
	FOnBossDefeatTransitionReady OnDefeatTransitionReady;

	/** Fired once after a terminal result has cleaned up all encounter-owned gameplay actors. */
	UPROPERTY(BlueprintAssignable, Category="Boss|Events")
	FOnSideScrollingBossEncounterResolved OnEncounterResolved;

	UFUNCTION(BlueprintPure, Category="Boss")
	ESideScrollingBossEncounterState GetEncounterState() const { return EncounterState; }

	UFUNCTION(BlueprintPure, Category="Boss")
	ESideScrollingBossPattern GetActivePattern() const { return ActivePattern; }

	UFUNCTION(BlueprintPure, Category="Boss")
	ASideScrollingBossPresentation* GetPresentationActor() const { return PresentationActor; }

	UFUNCTION(BlueprintPure, Category="Boss")
	ESideScrollingBossEncounterMode GetEncounterMode() const { return EncounterMode; }

	UFUNCTION(BlueprintPure, Category="Boss")
	int32 GetRebellionDifficultyTier() const { return RebellionDifficultyTier; }

	/** Enables or disables new trigger/manual starts. Disabling an active encounter does not abort it. */
	UFUNCTION(BlueprintCallable, Category="Boss")
	void SetEncounterEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category="Boss")
	bool IsEncounterEnabled() const { return bEncounterEnabled; }

	/** Configure a dormant encounter. Tier one is the first rebellion rematch. */
	UFUNCTION(BlueprintCallable, Category="Boss")
	void ConfigureEncounter(
		ESideScrollingBossEncounterMode NewMode,
		int32 NewRebellionDifficultyTier = 1);

	UFUNCTION(BlueprintCallable, Category="Boss")
	void StartEncounter();

	/**
	 * Idempotently stops the encounter, removes its hazards and boss, and emits Result once.
	 * Automatic player respawning deliberately remains disabled for the owning flow to resolve.
	 */
	UFUNCTION(BlueprintCallable, Category="Boss")
	void FinishEncounter(ESideScrollingBossEncounterResult Result);

	virtual void ReceiveTrigger_Implementation(const FTriggerReceiverContext& Context) override;

	/** Story scripting and PIE validation can advance directly to the execution sequence. */
	UFUNCTION(BlueprintCallable, Category="Boss")
	void TriggerFinale();

	// State context API. These are C++-only building blocks used by concrete boss states.
	void TransitionTo(TSubclassOf<USideScrollingBossState> StateClass);
	void SetStatePresentation(ESideScrollingBossEncounterState NewState, ESideScrollingBossPattern NewPattern);
	void BeginAttackCycle();

	/** Raw number of completed attack-cycle starts, retained for presentation and diagnostics. */
	int32 GetCycleIndex() const { return CycleIndex; }
	/** Raw cycle plus the rebellion difficulty offset used by attack states. */
	int32 GetEffectiveCycleIndex() const;
	float GetConfiguredBossMaxHealth() const;
	bool UsesStoryForcedLoss() const
	{
		return EncounterMode == ESideScrollingBossEncounterMode::StoryForcedLoss;
	}
	float GetArenaHalfWidth() const { return ArenaHalfWidth; }
	FVector GetArenaCenter() const { return GetActorLocation(); }
	float GetExhaustedWindowDuration() const { return ExhaustedWindowDuration; }
	float GetDamagePerExhaustedWindow() const { return static_cast<float>(DamagePerExhaustedWindow); }
	APawn* GetPlayerPawn() const { return PlayerPawn; }
	ASideScrollingBossCube* GetBossCube() const { return BossCube; }

	ASideScrollingBossProjectile* SpawnBossProjectile(
		const FVector& Location, const FVector& Direction, float Speed);
	ASideScrollingBossLaser* SpawnBossLaser(
		const FVector& Location, const FSideScrollingBossLaserSpec& Spec);
	void ClearBossHazards();

	void DeployPlatforms(int32 FormationIndex);
	void MovePlatformsToFormation(int32 FormationIndex, float Duration);
	void RetractPlatforms(float Duration);
	TArray<FVector> GetPlatformFormationLocations(int32 FormationIndex) const;

	void BeginFinalePresentation();
	void ReturnToArenaCamera();
	void FireFinalLaser();
	void BeginDefeatPresentation();
	void FinishDefeatFade();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(VisibleAnywhere, Category="Boss|Arena")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category="Boss|Arena")
	TObjectPtr<UBoxComponent> EntranceBarrier;

	UPROPERTY(VisibleAnywhere, Category="Boss|Arena")
	TObjectPtr<UStaticMeshComponent> BarrierMesh;

	UPROPERTY(VisibleAnywhere, Category="Boss|Camera")
	TObjectPtr<UCameraComponent> ArenaCamera;

	/** Place the presentation actor independently in the level, then assign it with the eyedropper. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Boss|References",
		meta=(AllowPrivateAccess="true"))
	TObjectPtr<ASideScrollingBossPresentation> PresentationActor;

	UPROPERTY(EditAnywhere, Category="Boss|Arena", meta=(ClampMin=500, Units="cm"))
	float ArenaHalfWidth = 1900.0f;

	UPROPERTY(EditAnywhere, Category="Boss|Combat", meta=(ClampMin=1))
	int32 DamagePerExhaustedWindow = 4;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Boss|Combat",
		meta=(AllowPrivateAccess="true"))
	ESideScrollingBossEncounterMode EncounterMode =
		ESideScrollingBossEncounterMode::StoryForcedLoss;

	/** One-based tier. The companion system passes RebellionCount + 1. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Boss|Combat",
		meta=(ClampMin=1, AllowPrivateAccess="true"))
	int32 RebellionDifficultyTier = 1;

	UPROPERTY(EditAnywhere, Category="Boss|Combat", meta=(ClampMin=1, Units="s"))
	float ExhaustedWindowDuration = 5.0f;

	UPROPERTY(EditAnywhere, Category="Boss|Combat")
	FText BossDisplayName = NSLOCTEXT("Boss", "DemonLordCube", "DEMON LORD'S CUBE");

	UPROPERTY(EditAnywhere, Category="Boss|Platforms")
	FVector PlatformSize = FVector(360.0f, 160.0f, 30.0f);

	UPROPERTY(EditAnywhere, Category="Boss|Platforms", meta=(Units="cm"))
	float PlatformCenterHeight = 130.0f;

	UPROPERTY(EditAnywhere, Category="Boss|Classes")
	TSubclassOf<ASideScrollingBossCube> BossClass;

	UPROPERTY(EditAnywhere, Category="Boss|Classes")
	TSubclassOf<ASideScrollingBossProjectile> ProjectileClass;

	UPROPERTY(EditAnywhere, Category="Boss|Classes")
	TSubclassOf<ASideScrollingBossLaser> LaserClass;

	UPROPERTY(EditAnywhere, Category="Boss|Classes")
	TSubclassOf<ASideScrollingBossPlatform> PlatformClass;

	UPROPERTY(EditAnywhere, Category="Boss|Materials")
	TObjectPtr<UMaterialInterface> CubeMaterial;

	UPROPERTY(EditAnywhere, Category="Boss|Materials")
	TObjectPtr<UMaterialInterface> HazardMaterial;

	UPROPERTY(EditAnywhere, Category="Boss|Materials")
	TObjectPtr<UMaterialInterface> TelegraphMaterial;

	UPROPERTY(EditAnywhere, Category="Boss|Platforms")
	TObjectPtr<UMaterialInterface> PlatformMaterial;

	UPROPERTY(VisibleInstanceOnly, Category="Boss")
	ESideScrollingBossEncounterState EncounterState = ESideScrollingBossEncounterState::Dormant;

	UPROPERTY(VisibleInstanceOnly, Category="Boss")
	ESideScrollingBossPattern ActivePattern = ESideScrollingBossPattern::None;

	/** Runtime gate used by owning progression flows to prevent a completed story encounter retriggering. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Boss|Encounter",
		meta=(AllowPrivateAccess="true"))
	bool bEncounterEnabled = true;

	UPROPERTY(Transient)
	TObjectPtr<USideScrollingBossState> CurrentState;

	UPROPERTY(Transient)
	TObjectPtr<ASideScrollingBossCube> BossCube;

	UPROPERTY(Transient)
	TObjectPtr<APawn> PlayerPawn;

	UPROPERTY(Transient)
	TObjectPtr<UHealthComponent> PlayerHealth;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ASideScrollingBossPlatform>> BossPlatforms;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<AActor>> ActiveHazards;

	UFUNCTION()
	void HandlePlayerDeath(FCombatHitData KillingHit);

	UFUNCTION()
	void HandleBossHealthChanged(float CurrentHealth, float MaxHealth);

	void SpawnBoss();
	void StartEncounterForPawn(APawn* InPlayerPawn);
	void CleanupEncounter(bool bRestorePlayerView);
	void EnsurePlatforms();
	void SwitchToArenaCamera(float BlendTime);
	void SwitchToThroneCamera(float BlendTime);
	void ApplyArenaMaterials();

	int32 CycleIndex = 0;
	bool bEncounterStarted = false;
	bool bFinishingEncounter = false;
	bool bResultBroadcast = false;
};
