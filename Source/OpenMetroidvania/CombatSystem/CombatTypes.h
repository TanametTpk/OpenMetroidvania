// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CombatTypes.generated.h"

UENUM(BlueprintType)
enum class ECombatTeam : uint8
{
	Neutral,
	Player,
	Enemy
};

USTRUCT(BlueprintType)
struct FCombatHitData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category="Combat")
	TObjectPtr<AActor> SourceActor = nullptr;

	UPROPERTY(BlueprintReadWrite, Category="Combat")
	ECombatTeam SourceTeam = ECombatTeam::Neutral;

	UPROPERTY(BlueprintReadWrite, Category="Combat", meta=(ClampMin=0))
	float Damage = 0.0f;

	UPROPERTY(BlueprintReadWrite, Category="Combat")
	FVector ImpactPoint = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite, Category="Combat")
	FVector Impulse = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite, Category="Combat")
	int32 AttackId = INDEX_NONE;
};
