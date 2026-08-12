#include "TriggerSystem/TeleportDestination.h"

#include "Components/ArrowComponent.h"

ATeleportDestination::ATeleportDestination()
{
	PrimaryActorTick.bCanEverTick = false;

	DestinationArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("DestinationArrow"));
	SetRootComponent(DestinationArrow);
	DestinationArrow->SetArrowColor(FColor(0, 200, 255));
	DestinationArrow->SetArrowSize(1.5f);
	DestinationArrow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DestinationArrow->SetHiddenInGame(true);
}
