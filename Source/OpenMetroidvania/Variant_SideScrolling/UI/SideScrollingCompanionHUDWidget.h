// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SideScrollingCompanionHUDWidget.generated.h"

class UBorder;
class UProgressBar;
class UTextBlock;

/** UI-only states keep this widget independent of the persistent companion subsystem. */
UENUM(BlueprintType)
enum class ESideScrollingCompanionHUDState : uint8
{
	Locked,
	Allied,
	RebellionPending,
	Transitioning,
	Rebelling,
	Lost
};

/** Native, event-driven Demon Lord heart display. It performs no per-frame polling or animation. */
UCLASS()
class OPENMETROIDVANIA_API USideScrollingCompanionHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Companion|UI")
	void SetCompanionSnapshot(ESideScrollingCompanionHUDState State, float CurrentHeart, float MaxHeart);

	UFUNCTION(BlueprintCallable, Category="Companion|UI")
	void HideCompanion();

	/** Briefly explains why an assist request did not fire. */
	UFUNCTION(BlueprintCallable, Category="Companion|UI")
	void ShowAssistRejected(const FText& Reason, float Duration = 1.5f);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

private:
	void ApplyStateVisuals(ESideScrollingCompanionHUDState State);
	void RestoreStateStatus();

	UPROPERTY(Transient)
	TObjectPtr<UBorder> CompanionPanel;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CompanionNameText;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> HeartBar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HeartValueText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;

	ESideScrollingCompanionHUDState CurrentState = ESideScrollingCompanionHUDState::Locked;
	FTimerHandle StatusResetTimer;
};
