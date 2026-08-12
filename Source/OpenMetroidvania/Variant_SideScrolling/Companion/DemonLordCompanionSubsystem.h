// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CompanionTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DemonLordCompanionSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnCompanionSnapshotChanged,
	FCompanionSnapshot, Snapshot);

/**
 * Owns the persistent Demon Lord relationship state.
 *
 * World actors request atomic transitions here instead of changing heart and
 * bond state independently. Transient arena/assist presentation stays outside
 * this subsystem and is deliberately not saved.
 */
UCLASS()
class OPENMETROIDVANIA_API UDemonLordCompanionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr float MaxHeartValue = 100.0f;
	static constexpr float AssistHeartCost = 20.0f;
	static constexpr float RebellionWinHeart = 40.0f;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintPure, Category="Companion")
	FCompanionSnapshot GetSnapshot() const;

	/** Returns the tier for the current pre-cost heart value when assist is legal. */
	UFUNCTION(BlueprintPure, Category="Companion")
	bool TryGetAssistTier(ECompanionAssistTier& OutTier) const;

	/** Idempotently recruits the companion. Returns false if state is ineligible or persistence fails. */
	UFUNCTION(BlueprintCallable, Category="Companion")
	bool UnlockCompanion();

	/** Atomically persists one assist cost. The caller must first confirm its spawn and targets. */
	UFUNCTION(BlueprintCallable, Category="Companion")
	bool CommitAssistCost();

	/**
	 * Adds heart and returns the amount actually accepted. A zero return means
	 * the caller must not consume the gift, including on persistence failure.
	 * Pending rebellion is cancelled only when the caller explicitly grants permission.
	 */
	UFUNCTION(BlueprintCallable, Category="Companion")
	float TryAddHeart(float Amount, FName Source, bool bAllowPendingCancel);

	/** Resolves a pending rebellion victory, restores 40 heart, and advances its difficulty count. */
	UFUNCTION(BlueprintCallable, Category="Companion")
	bool ResolveRebellionWin();

	/** Resolves a pending rebellion loss. Lost is immutable during normal play. */
	UFUNCTION(BlueprintCallable, Category="Companion")
	bool ResolveRebellionLoss();

	/** Deletes companion progress outside Shipping builds. */
	UFUNCTION(BlueprintCallable, Category="Companion", meta=(DevelopmentOnly))
	bool ResetProgressForDevelopment();

	UPROPERTY(BlueprintAssignable, Category="Companion|Events")
	FOnCompanionSnapshotChanged OnCompanionSnapshotChanged;

private:
	static FCompanionSnapshot MakeDefaultSnapshot();
	static FCompanionSnapshot NormalizeSnapshot(const FCompanionSnapshot& Candidate);
	static ECompanionAssistTier DetermineAssistTier(float Heart);

	void LoadProgress();
	bool SaveProgress(const FCompanionSnapshot& Candidate) const;
	bool CommitSnapshot(const FCompanionSnapshot& NewSnapshot);

	UPROPERTY(Transient)
	FCompanionSnapshot Snapshot;

	bool bPersistenceEnabled = false;
};
