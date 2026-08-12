#pragma once

#include "CoreMinimal.h"
#include "FragmentEventActor.h"
#include "FragmentBeginPlayEvent.generated.h"

/** Starts its fragment event after local player zero has a valid player-controlled pawn. */
UCLASS()
class OPENMETROIDVANIA_API AFragmentBeginPlayEvent final : public AFragmentEventActor
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void TryStartForLocalPlayer();
	void TryStartForPlayerPawn(APawn* PlayerPawn);

	FTimerHandle PlayerWaitTimerHandle;

#if WITH_DEV_AUTOMATION_TESTS
	friend class FFragmentBeginPlayEventExecutionTest;
#endif
};
