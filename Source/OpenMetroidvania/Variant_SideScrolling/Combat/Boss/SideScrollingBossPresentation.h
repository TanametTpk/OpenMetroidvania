// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SideScrollingBossPresentation.generated.h"

class UArrowComponent;
class UCameraComponent;
class UMaterialInterface;
class UPointLightComponent;
class USceneComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

/**
 * Placeable visual counterpart for a boss encounter.
 * It owns art, cinematic framing, presentation lights, and designer-authored events,
 * but contains no combat rules.
 */
UCLASS(Blueprintable)
class OPENMETROIDVANIA_API ASideScrollingBossPresentation : public AActor
{
	GENERATED_BODY()

public:
	ASideScrollingBossPresentation();

	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION(BlueprintPure, Category="Boss|Presentation")
	FTransform GetArtifactSpawnTransform() const;

	UFUNCTION(BlueprintPure, Category="Boss|Presentation")
	UCameraComponent* GetThroneCamera() const { return ThroneCamera; }

	void SetThroneCameraActive(bool bActive);
	void SetFinaleChargeActive(bool bActive);
	void NotifyEncounterStarted();
	void NotifyBossExhausted();
	void NotifyFinaleStarted();
	void NotifyDefeat();

protected:
	UFUNCTION(BlueprintImplementableEvent, Category="Boss|Presentation",
		meta=(DisplayName="On Encounter Started"))
	void BP_OnEncounterStarted();

	UFUNCTION(BlueprintImplementableEvent, Category="Boss|Presentation",
		meta=(DisplayName="On Boss Exhausted"))
	void BP_OnBossExhausted();

	UFUNCTION(BlueprintImplementableEvent, Category="Boss|Presentation",
		meta=(DisplayName="On Finale Started"))
	void BP_OnFinaleStarted();

	UFUNCTION(BlueprintImplementableEvent, Category="Boss|Presentation",
		meta=(DisplayName="On Defeat"))
	void BP_OnDefeat();

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Boss|Presentation",
		meta=(AllowPrivateAccess="true"))
	TObjectPtr<USceneComponent> SceneRoot;

	/** Replace this single placeholder mesh with the final chair or throne asset. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Boss|Presentation",
		meta=(AllowPrivateAccess="true"))
	TObjectPtr<UStaticMeshComponent> ChairMesh;

	/** Assign the Demon Lord skeletal mesh and sitting pose in the Blueprint child. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Boss|Presentation",
		meta=(AllowPrivateAccess="true"))
	TObjectPtr<USkeletalMeshComponent> DemonLordMesh;

	/** Where the flying artifact first appears. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Boss|Presentation",
		meta=(AllowPrivateAccess="true"))
	TObjectPtr<UArrowComponent> ArtifactSpawnPoint;

	/** Designer-adjustable camera used for the throne/finale shot. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Boss|Presentation",
		meta=(AllowPrivateAccess="true"))
	TObjectPtr<UCameraComponent> ThroneCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Boss|Presentation",
		meta=(AllowPrivateAccess="true"))
	TObjectPtr<UPointLightComponent> ChargeLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Presentation",
		meta=(AllowPrivateAccess="true"))
	TObjectPtr<UMaterialInterface> ChairMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Presentation",
		meta=(AllowPrivateAccess="true", ClampMin=0.0))
	float IdleChargeIntensity = 3500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boss|Presentation",
		meta=(AllowPrivateAccess="true", ClampMin=0.0))
	float FinaleChargeIntensity = 28000.0f;
};
