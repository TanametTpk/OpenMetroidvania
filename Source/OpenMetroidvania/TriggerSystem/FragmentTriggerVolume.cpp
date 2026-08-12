#include "FragmentTriggerVolume.h"

#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"

AFragmentTriggerVolume::AFragmentTriggerVolume()
{
	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	SetRootComponent(TriggerBox);
	TriggerBox->SetBoxExtent(FVector(100.0));
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AFragmentTriggerVolume::HandleBeginOverlap);
}

bool AFragmentTriggerVolume::TryTrigger(APawn* TriggeringPawn)
{
	return TryStartEvent(TriggeringPawn);
}

void AFragmentTriggerVolume::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryTrigger(Cast<APawn>(OtherActor));
}
