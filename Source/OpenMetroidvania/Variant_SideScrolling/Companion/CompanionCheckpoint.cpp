// Copyright Epic Games, Inc. All Rights Reserved.

#include "Variant_SideScrolling/Companion/CompanionCheckpoint.h"

#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Variant_SideScrolling/Companion/DemonLordCompanionDirector.h"
#include "Variant_SideScrolling/SideScrollingCharacter.h"
#include "Variant_SideScrolling/SideScrollingPlayerController.h"

ACompanionCheckpoint::ACompanionCheckpoint()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CheckpointTrigger"));
	SetRootComponent(TriggerBox);
	TriggerBox->SetBoxExtent(FVector(120.0f, 220.0f, 180.0f));
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	ReturnPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("ReturnPoint"));
	ReturnPoint->SetupAttachment(TriggerBox);
	ReturnPoint->SetRelativeLocation(FVector(0.0f, 0.0f, 100.0f));
}

void ACompanionCheckpoint::BeginPlay()
{
	Super::BeginPlay();
	TriggerBox->OnComponentBeginOverlap.AddUniqueDynamic(
		this, &ACompanionCheckpoint::HandleBeginOverlap);
}

void ACompanionCheckpoint::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	TriggerBox->OnComponentBeginOverlap.RemoveAll(this);
	Super::EndPlay(EndPlayReason);
}

FTransform ACompanionCheckpoint::GetReturnTransform() const
{
	return ReturnPoint->GetComponentTransform();
}

void ACompanionCheckpoint::HandleBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComponent,
	const int32 OtherBodyIndex,
	const bool bFromSweep,
	const FHitResult& SweepResult)
{
	ASideScrollingCharacter* Character = Cast<ASideScrollingCharacter>(OtherActor);
	if (!Character || !Character->IsPlayerControlled())
	{
		return;
	}

	const FTransform ReturnTransform = GetReturnTransform();
	if (ASideScrollingPlayerController* Controller =
		Cast<ASideScrollingPlayerController>(Character->GetController()))
	{
		Controller->SetRespawnTransform(ReturnTransform);
	}

	if (ADemonLordCompanionDirector* Director =
		ADemonLordCompanionDirector::FindForWorld(this))
	{
		Director->NotifyCheckpointReached(ReturnTransform);
	}
}
