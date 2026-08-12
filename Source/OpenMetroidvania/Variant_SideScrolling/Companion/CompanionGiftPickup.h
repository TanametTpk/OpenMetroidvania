// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CompanionGiftPickup.generated.h"

class ACompanionGiftPickup;
class UPrimitiveComponent;
class USceneComponent;
class USphereComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnCompanionGiftRequested,
	ACompanionGiftPickup*, Pickup, AActor*, Collector, float, HeartAmount, FName, Source);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCompanionGiftAccepted,
	ACompanionGiftPickup*, Pickup, AActor*, Collector);

/** Mesh-configurable gift that is consumed only after an external heart service accepts its request. */
UCLASS(Blueprintable)
class OPENMETROIDVANIA_API ACompanionGiftPickup : public AActor
{
	GENERATED_BODY()

public:
	ACompanionGiftPickup();

	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(BlueprintAssignable, Category="Companion|Gift")
	FOnCompanionGiftRequested OnGiftRequested;

	UPROPERTY(BlueprintAssignable, Category="Companion|Gift")
	FOnCompanionGiftAccepted OnGiftAccepted;

	/** Must be called synchronously by the gift-request listener. Rejection leaves the pickup available. */
	UFUNCTION(BlueprintCallable, Category="Companion|Gift")
	bool ResolveGiftRequest(bool bAccepted);

	UFUNCTION(BlueprintPure, Category="Companion|Gift")
	float GetHeartValue() const { return HeartValue; }

	UFUNCTION(BlueprintPure, Category="Companion|Gift")
	FName GetGiftSource() const { return GiftSource; }

protected:
	UFUNCTION(BlueprintImplementableEvent, Category="Companion|Gift", meta=(DisplayName="On Gift Collected"))
	void BP_OnGiftCollected(AActor* Collector);

	UFUNCTION(BlueprintImplementableEvent, Category="Companion|Gift", meta=(DisplayName="On Gift Rejected"))
	void BP_OnGiftRejected(AActor* Collector);

private:
	UFUNCTION()
	void HandleSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep,
		const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Companion|Gift|Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Companion|Gift|Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<USphereComponent> PickupSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Companion|Gift|Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UStaticMeshComponent> GiftMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion|Gift", meta=(AllowPrivateAccess="true", ClampMin=0.0))
	float HeartValue = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion|Gift", meta=(AllowPrivateAccess="true"))
	FName GiftSource = TEXT("SalmonSushi");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion|Gift", meta=(AllowPrivateAccess="true", ClampMin=0.0, Units="s"))
	float CollectedDestroyDelay = 0.25f;

	UPROPERTY(Transient)
	TObjectPtr<AActor> PendingCollector;

	bool bRequestInProgress = false;
	bool bConsumed = false;
};
