#pragma once

#include "CoreMinimal.h"
#include "FragmentEventActor.h"
#include "FragmentTriggerVolume.generated.h"

class APawn;
class UBoxComponent;

/** Executes an ordered list of native fragments when a player-controlled pawn enters the box. */
UCLASS()
class OPENMETROIDVANIA_API AFragmentTriggerVolume : public AFragmentEventActor
{
	GENERATED_BODY()

public:
	AFragmentTriggerVolume();

	/** Attempts to start this volume for a player-controlled pawn. */
	bool TryTrigger(APawn* TriggeringPawn);

private:
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep,
		const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UBoxComponent> TriggerBox;
};
