// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CompanionTypes.generated.h"

/** Persistent relationship states for the Demon Lord companion. */
UENUM(BlueprintType)
enum class ECompanionBondState : uint8
{
	Locked,
	Allied,
	RebellionPending,
	Lost
};

/** Assist strength is selected from the heart value before its cost is paid. */
UENUM(BlueprintType)
enum class ECompanionAssistTier : uint8
{
	Low,
	Medium,
	High
};

/** Read-only value snapshot broadcast whenever persistent companion progress changes. */
USTRUCT(BlueprintType)
struct OPENMETROIDVANIA_API FCompanionSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Companion")
	ECompanionBondState State = ECompanionBondState::Locked;

	UPROPERTY(BlueprintReadOnly, Category="Companion")
	float Heart = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category="Companion")
	float MaxHeart = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category="Companion")
	int32 RebellionCount = 0;
};

