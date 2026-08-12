// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CompanionTypes.h"
#include "GameFramework/SaveGame.h"
#include "CompanionSaveGame.generated.h"

/** Versioned persistent payload for the Demon Lord companion. */
UCLASS()
class OPENMETROIDVANIA_API UCompanionSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 CurrentVersion = 1;

	UPROPERTY(SaveGame)
	int32 Version = CurrentVersion;

	UPROPERTY(SaveGame)
	ECompanionBondState State = ECompanionBondState::Locked;

	UPROPERTY(SaveGame)
	float Heart = 100.0f;

	UPROPERTY(SaveGame)
	int32 RebellionCount = 0;
};

