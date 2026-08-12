// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SideScrollingBossPlatform.generated.h"

class UMaterialInterface;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

/** Movable platform summoned by the Demon Lord cube during laser patterns. */
UCLASS()
class OPENMETROIDVANIA_API ASideScrollingBossPlatform : public AActor
{
	GENERATED_BODY()

public:
	ASideScrollingBossPlatform();

	virtual void Tick(float DeltaSeconds) override;

	void Initialize(const FVector& RetractedLocation, const FVector& Size, UMaterialInterface* Material);
	void MoveToLocation(const FVector& TargetLocation, float Duration);
	void Retract(float Duration);

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> PlatformMesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> PlatformLight;

	FVector RetractedTarget = FVector::ZeroVector;
	FVector MoveStart = FVector::ZeroVector;
	FVector MoveTarget = FVector::ZeroVector;
	float MoveDuration = 0.0f;
	float MoveElapsed = 0.0f;
	bool bMoving = false;
};
