// Copyright Epic Games, Inc. All Rights Reserved.

#include "CompanionGiftPickup.h"

#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Variant_SideScrolling/Companion/DemonLordCompanionDirector.h"

ACompanionGiftPickup::ACompanionGiftPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	GiftMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GiftMesh"));
	GiftMesh->SetupAttachment(SceneRoot);
	GiftMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GiftMesh->SetGenerateOverlapEvents(false);

	PickupSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickupSphere"));
	PickupSphere->SetupAttachment(SceneRoot);
	PickupSphere->SetSphereRadius(80.0f);
	PickupSphere->SetCollisionObjectType(ECC_WorldDynamic);
	PickupSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupSphere->OnComponentBeginOverlap.AddDynamic(this, &ACompanionGiftPickup::HandleSphereOverlap);
}

void ACompanionGiftPickup::BeginPlay()
{
	Super::BeginPlay();
	if (ADemonLordCompanionDirector* Director =
		ADemonLordCompanionDirector::FindForWorld(this))
	{
		Director->RegisterGiftPickup(this);
	}
}

void ACompanionGiftPickup::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ADemonLordCompanionDirector* Director =
		ADemonLordCompanionDirector::FindForWorld(this))
	{
		Director->UnregisterGiftPickup(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ACompanionGiftPickup::HandleSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (bConsumed || bRequestInProgress || !Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}

	bRequestInProgress = true;
	PendingCollector = OtherActor;
	OnGiftRequested.Broadcast(this, OtherActor, HeartValue, GiftSource);

	// Requests are deliberately synchronous so a missing listener cannot consume or lock the pickup.
	if (bRequestInProgress)
	{
		bRequestInProgress = false;
		PendingCollector = nullptr;
	}
}

bool ACompanionGiftPickup::ResolveGiftRequest(bool bAccepted)
{
	if (!bRequestInProgress || bConsumed)
	{
		return false;
	}

	AActor* Collector = PendingCollector.Get();
	bRequestInProgress = false;
	PendingCollector = nullptr;

	if (!bAccepted)
	{
		BP_OnGiftRejected(Collector);
		return true;
	}

	bConsumed = true;
	PickupSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OnGiftAccepted.Broadcast(this, Collector);
	BP_OnGiftCollected(Collector);

	if (CollectedDestroyDelay <= 0.0f)
	{
		Destroy();
	}
	else
	{
		SetLifeSpan(CollectedDestroyDelay);
	}

	return true;
}
