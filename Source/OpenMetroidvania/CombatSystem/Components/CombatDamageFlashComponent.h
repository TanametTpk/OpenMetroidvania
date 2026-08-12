// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CombatTypes.h"
#include "Components/ActorComponent.h"
#include "CombatDamageFlashComponent.generated.h"

class UHealthComponent;
class UMaterialInterface;
class UMeshComponent;

/**
 * Briefly applies an overlay material to every mesh owned by a damaged actor.
 * The overlay approach works without requiring flash parameters in each character material.
 */
UCLASS(ClassGroup=(Combat), BlueprintType, meta=(BlueprintSpawnableComponent))
class OPENMETROIDVANIA_API UCombatDamageFlashComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatDamageFlashComponent();

	UFUNCTION(BlueprintCallable, Category="Combat|Feedback")
	void PlayDamageFlash();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Additive overlay drawn while the owner is flashing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Feedback")
	TObjectPtr<UMaterialInterface> FlashMaterial;

	/** How long a confirmed damage flash remains visible. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Feedback",
		meta=(ClampMin=0.01, ClampMax=1.0, Units="s"))
	float FlashDuration = 0.09f;

private:
	UFUNCTION()
	void HandleDamaged(FCombatHitData HitData);

	void CacheOwnerMeshes();
	void RestoreOverlayMaterials();

	UPROPERTY(Transient)
	TObjectPtr<UHealthComponent> HealthComponent;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMeshComponent>> OwnerMeshes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInterface>> OriginalOverlayMaterials;

	FTimerHandle FlashTimer;
	bool bFlashActive = false;
};
