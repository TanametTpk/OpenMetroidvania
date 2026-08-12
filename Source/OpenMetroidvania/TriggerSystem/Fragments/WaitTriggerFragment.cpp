#include "TriggerSystem/Fragments/WaitTriggerFragment.h"

#include "Engine/World.h"

void UWaitTriggerFragment::ExecuteFragment(const FTriggerFragmentContext& Context)
{
	if (DurationSeconds <= 0.0f)
	{
		Succeed();
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		Fail(TEXT("A valid world is required to start a wait."));
		return;
	}

	World->GetTimerManager().SetTimer(
		WaitTimerHandle,
		this,
		&UWaitTriggerFragment::HandleWaitFinished,
		DurationSeconds,
		false);
}

void UWaitTriggerFragment::CancelFragment()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(WaitTimerHandle);
	}
	WaitTimerHandle.Invalidate();
}

void UWaitTriggerFragment::HandleWaitFinished()
{
	WaitTimerHandle.Invalidate();
	Succeed();
}
