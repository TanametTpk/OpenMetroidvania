#pragma once

#include "CoreMinimal.h"
#include "TriggerSystem/TriggerFragment.h"
#include "TeleportTriggerFragment.generated.h"

class ATeleportDestination;

/** Moves the triggering player pawn to a selected teleport destination. */
UCLASS(DisplayName="Teleport Player")
class OPENMETROIDVANIA_API UTeleportTriggerFragment final : public UTriggerFragment
{
	GENERATED_BODY()

public:
	void SetDestination(ATeleportDestination* InDestination) { Destination = InDestination; }
	ATeleportDestination* GetDestination() const { return Destination; }

protected:
	virtual void ExecuteFragment(const FTriggerFragmentContext& Context) override;

private:
	/** Marker in this level that supplies the player's destination location and rotation. */
	UPROPERTY(EditInstanceOnly, Category="Teleport")
	TObjectPtr<ATeleportDestination> Destination;
};
