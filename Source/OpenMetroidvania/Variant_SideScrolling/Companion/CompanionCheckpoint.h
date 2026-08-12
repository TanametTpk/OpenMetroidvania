// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CompanionCheckpoint.generated.h"

class UArrowComponent;
class UBoxComponent;

/**
 * Reusable side-scrolling checkpoint. It records the player's safe return
 * transform and gives a pending Demon Lord rebellion a safe place to start.
 */
UCLASS()
class OPENMETROIDVANIA_API ACompanionCheckpoint : public AActor
{
	GENERATED_BODY()

public:
	ACompanionCheckpoint();

	UFUNCTION(BlueprintPure, Category="Companion|Checkpoint")
	FTransform GetReturnTransform() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(VisibleAnywhere, Category="Companion|Checkpoint")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(VisibleAnywhere, Category="Companion|Checkpoint")
	TObjectPtr<UArrowComponent> ReturnPoint;

	UFUNCTION()
	void HandleBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComponent,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);
};
