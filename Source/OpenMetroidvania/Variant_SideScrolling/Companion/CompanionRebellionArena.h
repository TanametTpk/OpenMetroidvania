// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CompanionRebellionArena.generated.h"

class ASideScrollingBossEncounter;
class UArrowComponent;
class USceneComponent;

/** Runtime registration point living inside the Data-Layer-gated arena. */
UCLASS()
class OPENMETROIDVANIA_API ACompanionRebellionArena : public AActor
{
	GENERATED_BODY()

public:
	ACompanionRebellionArena();

	UFUNCTION(BlueprintPure, Category="Companion|Arena")
	FTransform GetPlayerSpawnTransform() const;

	UFUNCTION(BlueprintPure, Category="Companion|Arena")
	ASideScrollingBossEncounter* GetBossEncounter() const { return BossEncounter; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(VisibleAnywhere, Category="Companion|Arena")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category="Companion|Arena")
	TObjectPtr<UArrowComponent> PlayerSpawn;

	/** Assign the duel-mode encounter placed in the same Level Instance. */
	UPROPERTY(EditInstanceOnly, Category="Companion|Arena")
	TObjectPtr<ASideScrollingBossEncounter> BossEncounter;
};
