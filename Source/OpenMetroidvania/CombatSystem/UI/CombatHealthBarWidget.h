// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CombatHealthBarWidget.generated.h"

UCLASS(Abstract)
class OPENMETROIDVANIA_API UCombatHealthBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintImplementableEvent, Category="Combat|UI")
	void SetHealthPercent(float Percent);
};
