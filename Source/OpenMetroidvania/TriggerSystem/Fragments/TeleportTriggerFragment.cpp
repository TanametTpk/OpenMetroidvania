#include "TriggerSystem/Fragments/TeleportTriggerFragment.h"

#include "GameFramework/Pawn.h"
#include "TriggerSystem/TeleportDestination.h"

void UTeleportTriggerFragment::ExecuteFragment(const FTriggerFragmentContext& Context)
{
	APawn* TriggeringPawn = Context.TriggeringPawn.Get();
	if (!IsValid(TriggeringPawn))
	{
		Fail(TEXT("A valid triggering pawn is required to teleport."));
		return;
	}

	if (!IsValid(Destination))
	{
		Fail(TEXT("Teleport destination is not set or is no longer valid."));
		return;
	}

	if (!TriggeringPawn->TeleportTo(Destination->GetActorLocation(), Destination->GetActorRotation()))
	{
		Fail(FString::Printf(
			TEXT("Player could not teleport to destination '%s'; the destination may be blocked."),
			*Destination->GetName()));
		return;
	}

	Succeed();
}
