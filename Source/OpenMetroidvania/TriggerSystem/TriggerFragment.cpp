#include "TriggerFragment.h"

void UTriggerFragment::Execute(const FTriggerFragmentContext& Context, FOnTriggerFragmentCompleted Completion)
{
	if (bIsExecuting)
	{
		Completion.ExecuteIfBound(ETriggerFragmentResult::Failed, TEXT("Fragment is already executing."));
		return;
	}

	bIsExecuting = true;
	ExecutionContext = Context;
	CompletionDelegate = MoveTemp(Completion);
	ExecuteFragment(ExecutionContext);
}

void UTriggerFragment::Cancel()
{
	if (!bIsExecuting)
	{
		return;
	}

	CancelFragment();
	Finish(ETriggerFragmentResult::Cancelled, TEXT("Fragment execution was cancelled."));
}

void UTriggerFragment::Shutdown()
{
	Cancel();
	ShutdownFragment();
}

UWorld* UTriggerFragment::GetWorld() const
{
	return GetOuter() ? GetOuter()->GetWorld() : nullptr;
}

void UTriggerFragment::Succeed()
{
	Finish(ETriggerFragmentResult::Succeeded, FString());
}

void UTriggerFragment::Fail(FString ErrorMessage)
{
	Finish(ETriggerFragmentResult::Failed, MoveTemp(ErrorMessage));
}

void UTriggerFragment::Finish(const ETriggerFragmentResult Result, FString ErrorMessage)
{
	if (!bIsExecuting)
	{
		return;
	}

	bIsExecuting = false;
	ExecutionContext = FTriggerFragmentContext();
	FOnTriggerFragmentCompleted Completion = MoveTemp(CompletionDelegate);
	Completion.ExecuteIfBound(Result, ErrorMessage);
}
