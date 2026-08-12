// Copyright Epic Games, Inc. All Rights Reserved.

#include "Variant_SideScrolling/Companion/CompanionRebellionArena.h"

#include "Components/ArrowComponent.h"
#include "Components/SceneComponent.h"
#include "Variant_SideScrolling/Companion/DemonLordCompanionDirector.h"

ACompanionRebellionArena::ACompanionRebellionArena()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	PlayerSpawn = CreateDefaultSubobject<UArrowComponent>(TEXT("PlayerSpawn"));
	PlayerSpawn->SetupAttachment(SceneRoot);
	PlayerSpawn->SetRelativeLocation(FVector(-1200.0f, 0.0f, 100.0f));
}

void ACompanionRebellionArena::BeginPlay()
{
	Super::BeginPlay();
	if (ADemonLordCompanionDirector* Director =
		ADemonLordCompanionDirector::FindForWorld(this))
	{
		Director->RegisterRebellionArena(this);
	}
}

void ACompanionRebellionArena::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ADemonLordCompanionDirector* Director =
		ADemonLordCompanionDirector::FindForWorld(this))
	{
		Director->UnregisterRebellionArena(this);
	}
	Super::EndPlay(EndPlayReason);
}

FTransform ACompanionRebellionArena::GetPlayerSpawnTransform() const
{
	return PlayerSpawn->GetComponentTransform();
}
