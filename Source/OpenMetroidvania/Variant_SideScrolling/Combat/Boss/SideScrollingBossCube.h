// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SideScrollingBossCube.generated.h"

class UBoxComponent;
class UCombatDamageFlashComponent;
class UHealthComponent;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMeshComponent;

/** Damageable flying cube used by the Demon Lord encounter. */
UCLASS()
class OPENMETROIDVANIA_API ASideScrollingBossCube : public APawn
{
	GENERATED_BODY()

public:
	ASideScrollingBossCube();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintPure, Category="Boss")
	UHealthComponent* GetHealthComponent() const { return HealthComponent; }

	UFUNCTION(BlueprintCallable, Category="Boss")
	void SetDamageable(bool bNewDamageable);

	UFUNCTION(BlueprintPure, Category="Boss")
	bool IsDamageable() const { return bDamageable; }

	UFUNCTION(BlueprintCallable, Category="Boss")
	void MoveToLocation(const FVector& TargetLocation, float Duration);

	UFUNCTION(BlueprintCallable, Category="Boss")
	void SetFlightMode(bool bNewFlightMode);

	void SetVisualMaterial(UMaterialInterface* Material);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category="Boss")
	TObjectPtr<UBoxComponent> DamageBox;

	UPROPERTY(VisibleAnywhere, Category="Boss")
	TObjectPtr<UStaticMeshComponent> CubeMesh;

	UPROPERTY(VisibleAnywhere, Category="Boss")
	TObjectPtr<UPointLightComponent> GlowLight;

	UPROPERTY(VisibleAnywhere, Category="Boss")
	TObjectPtr<UHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, Category="Boss|Feedback")
	TObjectPtr<UCombatDamageFlashComponent> DamageFlashComponent;

	FVector MoveStart = FVector::ZeroVector;
	FVector MoveTarget = FVector::ZeroVector;
	float MoveDuration = 0.0f;
	float MoveElapsed = 0.0f;
	float FlightTime = 0.0f;
	bool bMoving = false;
	bool bFlightMode = true;
	bool bDamageable = false;
};
