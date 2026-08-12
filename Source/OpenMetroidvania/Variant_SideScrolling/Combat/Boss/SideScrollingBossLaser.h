// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SideScrollingBossLaser.generated.h"

class UBoxComponent;
class UMaterialInterface;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ESideScrollingBossLaserOrientation : uint8
{
	Horizontal,
	Vertical
};

USTRUCT(BlueprintType)
struct FSideScrollingBossLaserSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ESideScrollingBossLaserOrientation Orientation = ESideScrollingBossLaserOrientation::Horizontal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin=1.0, Units="cm"))
	float Length = 1000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin=1.0, Units="cm"))
	float Thickness = 80.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin=0.01, Units="s"))
	float TelegraphDuration = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin=0.01, Units="s"))
	float ActiveDuration = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin=0.0))
	float Damage = 1.0f;

	/** Disable collision and hit application while retaining the complete telegraph/beam presentation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bApplyGameplayDamage = true;
};

/** Telegraphing beam that can remain fixed or sweep through the X/Z plane. */
UCLASS()
class OPENMETROIDVANIA_API ASideScrollingBossLaser : public AActor
{
	GENERATED_BODY()

public:
	ASideScrollingBossLaser();

	virtual void Tick(float DeltaSeconds) override;

	void Initialize(const FSideScrollingBossLaserSpec& Spec, AActor* InSource,
		UMaterialInterface* TelegraphMaterial, UMaterialInterface* BeamMaterial);

	/** Compatibility overload for existing callers. */
	void Initialize(float Length, float Thickness, float TelegraphDuration, float ActiveDuration, float InDamage,
		AActor* InSource, UMaterialInterface* TelegraphMaterial, UMaterialInterface* BeamMaterial);

	void SetRotationSweep(float StartPitch, float EndPitch);

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> TelegraphMesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> BeamMesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> DamageBox;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> BeamLight;

	UFUNCTION()
	void ActivateBeam();

	UFUNCTION()
	void FinishBeam();

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void TryDamageActor(AActor* OtherActor);

	UPROPERTY()
	TObjectPtr<AActor> DamageSource;

	TSet<TWeakObjectPtr<AActor>> DamagedActors;
	FTimerHandle TelegraphTimer;
	FTimerHandle ActiveTimer;
	float Damage = 1.0f;
	float SweepStartPitch = 0.0f;
	float SweepEndPitch = 0.0f;
	float ActiveElapsed = 0.0f;
	float BeamDuration = 0.0f;
	bool bSweeping = false;
	bool bActive = false;
	bool bApplyGameplayDamage = true;
};
