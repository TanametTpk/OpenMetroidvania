// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CompanionTypes.h"
#include "GameFramework/Actor.h"
#include "DemonLordCompanionDirector.generated.h"

class ACompanionAssistActor;
class ACompanionGiftPickup;
class ACompanionRebellionArena;
class APawn;
class APlayerController;
class ASideScrollingBossEncounter;
class ASideScrollingCombatEnemy;
class UArrowComponent;
class UDataLayerAsset;
class UDemonLordCompanionSubsystem;
class USceneComponent;
enum class ESideScrollingBossEncounterResult : uint8;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnCompanionAssistRejected,
	FText, Reason);

UENUM(BlueprintType)
enum class ECompanionRebellionFlowState : uint8
{
	Idle,
	Preloaded,
	WaitingForAssist,
	FadingOut,
	Activating,
	Fighting,
	Returning,
	Respawning
};

/**
 * World-scoped facade for companion presentation, story handoff and rebellion travel.
 * Persistent values live in UDemonLordCompanionSubsystem; all actor/timer references
 * deliberately remain here so they cannot survive world cleanup.
 */
UCLASS()
class OPENMETROIDVANIA_API ADemonLordCompanionDirector : public AActor
{
	GENERATED_BODY()

public:
	ADemonLordCompanionDirector();

	static ADemonLordCompanionDirector* FindForWorld(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category="Companion")
	bool RequestAssist(APawn* Requester);

	/** Fired when a player request is rejected without spending heart. */
	UPROPERTY(BlueprintAssignable, Category="Companion|Assist")
	FOnCompanionAssistRejected OnAssistRequestRejected;

	/** Returns the heart amount accepted. A zero return means a pickup must remain. */
	UFUNCTION(BlueprintCallable, Category="Companion")
	float TryAddHeart(float Amount, FName Source);

	UFUNCTION(BlueprintCallable, Category="Companion|Checkpoint")
	void NotifyCheckpointReached(const FTransform& ReturnTransform);

	void RegisterRebellionArena(ACompanionRebellionArena* Arena);
	void UnregisterRebellionArena(ACompanionRebellionArena* Arena);
	void RegisterGiftPickup(ACompanionGiftPickup* Pickup);
	void UnregisterGiftPickup(ACompanionGiftPickup* Pickup);

	UFUNCTION(BlueprintPure, Category="Companion|Arena")
	ECompanionRebellionFlowState GetRebellionFlowState() const { return FlowState; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(VisibleAnywhere, Category="Companion")
	TObjectPtr<USceneComponent> SceneRoot;

	/** Director location is the post-boss respawn location; tune this arrow if needed. */
	UPROPERTY(VisibleAnywhere, Category="Companion|Recruitment")
	TObjectPtr<UArrowComponent> PostBossSpawn;

	UPROPERTY(EditInstanceOnly, Category="Companion|Recruitment")
	TObjectPtr<ASideScrollingBossEncounter> StoryBossEncounter;

	UPROPERTY(EditAnywhere, Category="Companion|Recruitment")
	FString RecruitmentDialogueId = TEXT("after_demon_lord_defeat");

	UPROPERTY(EditAnywhere, Category="Companion|Assist")
	TSubclassOf<ACompanionAssistActor> AssistActorClass;

	UPROPERTY(EditAnywhere, Category="Companion|Assist")
	TSubclassOf<ASideScrollingCombatEnemy> NormalEnemyClass;

	UPROPERTY(EditAnywhere, Category="Companion|Assist", meta=(Units="cm"))
	FVector AssistSpawnOffset = FVector(0.0f, 0.0f, 300.0f);

	/** Extra screen border used when deciding which enemies the assist may hit. */
	UPROPERTY(EditAnywhere, Category="Companion|Assist",
		meta=(ClampMin="0.0", ClampMax="0.25", UIMin="0.0", UIMax="0.15"))
	float AssistViewportMarginFraction = 0.05f;

	UPROPERTY(EditAnywhere, Category="Companion|Arena")
	TObjectPtr<UDataLayerAsset> RebellionArenaDataLayer;

	UPROPERTY(EditAnywhere, Category="Companion|Arena", meta=(ClampMin=0.0, Units="s"))
	float FadeDuration = 0.5f;

	UPROPERTY(EditAnywhere, Category="Companion|Arena", meta=(ClampMin=1.0, Units="s"))
	float ArenaActivationTimeout = 10.0f;

	UPROPERTY(VisibleInstanceOnly, Category="Companion|Arena")
	ECompanionRebellionFlowState FlowState = ECompanionRebellionFlowState::Idle;

	UPROPERTY(Transient)
	TObjectPtr<UDemonLordCompanionSubsystem> CompanionSubsystem;

	TWeakObjectPtr<ACompanionAssistActor> ActiveAssist;
	TWeakObjectPtr<ACompanionRebellionArena> ActiveArena;
	FTransform PendingReturnTransform;
	FTimerHandle FlowTimer;
	FTimerHandle ArenaReadyPollTimer;
	double ArenaActivationDeadline = 0.0;
	bool bRecruitmentInProgress = false;
	bool bReturnRequiresRespawn = false;
	bool bEndPlayInProgress = false;

	UFUNCTION()
	void HandleCompanionSnapshotChanged(FCompanionSnapshot Snapshot);

	UFUNCTION()
	void HandleStoryDefeatTransitionReady();

	UFUNCTION()
	void HandleAssistFinished(ACompanionAssistActor* AssistActor);

	UFUNCTION()
	void HandleGiftRequested(
		ACompanionGiftPickup* Pickup,
		AActor* Collector,
		float HeartAmount,
		FName Source);

	UFUNCTION()
	void HandleArenaEncounterResolved(ESideScrollingBossEncounterResult Result);

	UFUNCTION()
	void HandleRecruitmentDialogueEnded(FString DialogueId);

	UFUNCTION()
	void HandleRecruitmentDialogueFailed(FString DialogueId, FString ErrorMessage);

	void SynchronizeArenaPreload(const FCompanionSnapshot& Snapshot);
	void FinishRecruitment();
	void BeginRebellionTransition();
	void ActivateRebellionArena();
	void PollArenaReady();
	void StartRegisteredArena();
	void CompleteArenaReturn();
	void AbortArenaTransition(const TCHAR* Reason);
	void SetArenaDataLayerState(uint8 RuntimeState);
	void FadeScreen(float FromAlpha, float ToAlpha, float Duration, bool bHold);
	void SetPlayerTransitionLocked(bool bLocked);
	bool IsInsideAssistViewport(const AActor* Candidate, APlayerController* PlayerController) const;
	bool RejectAssistRequest(const FText& Reason);
};
