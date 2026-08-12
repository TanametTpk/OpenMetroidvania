// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SideScrollingBossLaser.h"
#include "CompanionAssistActor.generated.h"

class ACompanionAssistActor;
class UAnimationAsset;
class UArrowComponent;
class UMaterialInterface;
class USceneComponent;
class USkeletalMesh;
class USkeletalMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCompanionAssistFinished, ACompanionAssistActor*, AssistActor);

/**
 * Short-lived, timer-driven presentation for the Demon Lord assist.
 * The caller owns target selection; this actor only revalidates and damages that supplied list once.
 */
UCLASS(Blueprintable)
class OPENMETROIDVANIA_API ACompanionAssistActor : public AActor
{
	GENERATED_BODY()

public:
	ACompanionAssistActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** Starts the presentation. Returns false without scheduling an assist when no target is currently valid. */
	UFUNCTION(BlueprintCallable, Category="Companion|Assist")
	bool ActivateAssist(AActor* InDamageSource, const TArray<AActor*>& InTargets);

	UFUNCTION(BlueprintPure, Category="Companion|Assist")
	bool IsAssistActive() const { return bActivated && !bFinished; }

	UPROPERTY(BlueprintAssignable, Category="Companion|Assist")
	FOnCompanionAssistFinished OnAssistFinished;

protected:
	UFUNCTION(BlueprintImplementableEvent, Category="Companion|Assist", meta=(DisplayName="On Assist Charge Started"))
	void BP_OnAssistChargeStarted();

	UFUNCTION(BlueprintImplementableEvent, Category="Companion|Assist", meta=(DisplayName="On Assist Beam Fired"))
	void BP_OnAssistBeamFired(int32 DamagedTargetCount);

	UFUNCTION(BlueprintImplementableEvent, Category="Companion|Assist", meta=(DisplayName="On Assist Exit Started"))
	void BP_OnAssistExitStarted();

private:
	void ApplyVisualConfiguration();
	bool CanDamageTarget(const AActor* Target) const;
	bool DamageTarget(AActor* Target) const;
	void SpawnVisualLaser();
	void FireAssist();
	void BeginExit();
	void FinishAssist();
	void BroadcastFinishedOnce();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Companion|Assist|Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Companion|Assist|Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UStaticMeshComponent> CubeMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Companion|Assist|Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<USkeletalMeshComponent> DemonLordMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Companion|Assist|Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UArrowComponent> LaserOrigin;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion|Assist|Visuals", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UStaticMesh> CubeMeshAsset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion|Assist|Visuals", meta=(AllowPrivateAccess="true"))
	TObjectPtr<USkeletalMesh> DemonLordSkeletalMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion|Assist|Visuals", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UAnimationAsset> AssistAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion|Assist|Timing", meta=(AllowPrivateAccess="true", ClampMin=0.01, Units="s"))
	float ChargeDuration = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion|Assist|Timing", meta=(AllowPrivateAccess="true", ClampMin=0.01, Units="s"))
	float BeamDuration = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion|Assist|Timing", meta=(AllowPrivateAccess="true", ClampMin=0.0, Units="s"))
	float ExitDuration = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion|Assist|Damage", meta=(AllowPrivateAccess="true", ClampMin=0.0))
	float BossDamage = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion|Assist|Laser", meta=(AllowPrivateAccess="true"))
	TSubclassOf<ASideScrollingBossLaser> VisualLaserClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion|Assist|Laser", meta=(AllowPrivateAccess="true"))
	FSideScrollingBossLaserSpec VisualLaserSpec;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion|Assist|Laser", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UMaterialInterface> TelegraphMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion|Assist|Laser", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UMaterialInterface> BeamMaterial;

	TArray<TWeakObjectPtr<AActor>> PendingTargets;
	TWeakObjectPtr<AActor> DamageSource;
	TWeakObjectPtr<ASideScrollingBossLaser> SpawnedLaser;

	FTimerHandle FireTimer;
	FTimerHandle ExitTimer;
	FTimerHandle FinishTimer;
	bool bActivated = false;
	bool bFinished = false;
};

