// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SideScrollingBossHUDWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UVerticalBox;

/** Native screen-space boss health display with a delayed damage layer. */
UCLASS()
class OPENMETROIDVANIA_API USideScrollingBossHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Boss|UI")
	void ShowBoss(FText BossName, float CurrentHealth, float MaxHealth);

	UFUNCTION(BlueprintCallable, Category="Boss|UI")
	void UpdateBossHealth(float CurrentHealth, float MaxHealth);

	UFUNCTION(BlueprintCallable, Category="Boss|UI")
	void HideBoss();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void ApplyTransitionVisuals();

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> BossPanel;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BossNameText;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> DamageBar;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> HealthBar;

	float TargetPercent = 1.0f;
	float TransitionAlpha = 0.0f;
	bool bShowing = false;
	bool bHiding = false;
};
