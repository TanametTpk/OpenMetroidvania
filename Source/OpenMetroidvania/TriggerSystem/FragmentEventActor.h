#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TriggerFragment.h"
#include "FragmentEventActor.generated.h"

class APawn;

/** Executes an ordered list of native fragments when the event is started. */
UCLASS()
class OPENMETROIDVANIA_API AFragmentEventActor : public AActor
{
	GENERATED_BODY()

public:
	AFragmentEventActor();

	/**
	 * Attempts to start this event for a player-controlled pawn.
	 * When no pawn is supplied, local player zero is resolved immediately.
	 */
	UFUNCTION(BlueprintCallable, Category="Trigger")
	bool TryStartEvent(APawn* TriggeringPawn = nullptr);

	UFUNCTION(BlueprintPure, Category="Trigger")
	bool IsRunning() const { return bIsRunning; }

	UFUNCTION(BlueprintPure, Category="Trigger")
	bool HasTriggered() const { return bHasTriggered; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void AdvanceSequence();
	void HandleFragmentCompleted(ETriggerFragmentResult Result, const FString& ErrorMessage,
		uint32 RunId, int32 FragmentIndex);
	void FinishRun();
	void CancelRun();

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category="Trigger",
		meta=(AllowPrivateAccess="true"))
	TArray<TObjectPtr<UTriggerFragment>> Fragments;

	UPROPERTY(EditAnywhere, Category="Trigger")
	bool bTriggerOnce = true;

	UPROPERTY(Transient)
	TWeakObjectPtr<APawn> ActivePawn;

	bool bIsRunning = false;
	bool bHasTriggered = false;
	bool bIsAdvancing = false;
	bool bAdvanceRequested = false;
	int32 CurrentFragmentIndex = INDEX_NONE;
	uint32 ActiveRunId = 0;

#if WITH_DEV_AUTOMATION_TESTS
	friend class FFragmentTriggerVolumeExecutionTest;
	friend class FFragmentEventActorExecutionTest;
	friend class FFragmentBeginPlayEventExecutionTest;
#endif
};
