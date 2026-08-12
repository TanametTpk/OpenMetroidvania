#include "TriggerSystem/Fragments/InvokeTriggerReceiverFragment.h"

#include "TriggerSystem/FragmentEventActor.h"
#include "TriggerSystem/TriggerReceiver.h"

void UInvokeTriggerReceiverFragment::ExecuteFragment(const FTriggerFragmentContext& Context)
{
	if (!IsValid(TargetActor))
	{
		Fail(TEXT("Trigger receiver target is not set or is no longer valid."));
		return;
	}

	if (!TargetActor->GetClass()->ImplementsInterface(UTriggerReceiver::StaticClass()))
	{
		Fail(FString::Printf(
			TEXT("Target actor '%s' does not implement the trigger receiver interface."),
			*TargetActor->GetName()));
		return;
	}

	FTriggerReceiverContext ReceiverContext;
	ReceiverContext.TriggerSource = Context.EventActor.Get();
	ReceiverContext.TriggeringPawn = Context.TriggeringPawn.Get();
	ITriggerReceiver::Execute_ReceiveTrigger(TargetActor, ReceiverContext);
	Succeed();
}
