#include "FragmentEventActor.h"

#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "OpenMetroidvania.h"

AFragmentEventActor::AFragmentEventActor()
{
	PrimaryActorTick.bCanEverTick = false;
}

bool AFragmentEventActor::TryStartEvent(APawn* TriggeringPawn)
{
	if (!IsValid(TriggeringPawn))
	{
		TriggeringPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	}

	if (!IsValid(TriggeringPawn) || !TriggeringPawn->IsPlayerControlled())
	{
		return false;
	}

	if (bIsRunning || (bTriggerOnce && bHasTriggered))
	{
		return false;
	}

	bIsRunning = true;
	bHasTriggered = true;
	ActivePawn = TriggeringPawn;
	CurrentFragmentIndex = INDEX_NONE;
	++ActiveRunId;
	AdvanceSequence();
	return true;
}

void AFragmentEventActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelRun();
	for (UTriggerFragment* Fragment : Fragments)
	{
		if (IsValid(Fragment))
		{
			Fragment->Shutdown();
		}
	}

	Super::EndPlay(EndPlayReason);
}

void AFragmentEventActor::AdvanceSequence()
{
	if (!bIsRunning)
	{
		return;
	}

	if (bIsAdvancing)
	{
		bAdvanceRequested = true;
		return;
	}

	TGuardValue<bool> AdvancingGuard(bIsAdvancing, true);
	do
	{
		bAdvanceRequested = false;

		do
		{
			++CurrentFragmentIndex;
			if (CurrentFragmentIndex >= Fragments.Num())
			{
				FinishRun();
				return;
			}

			if (!IsValid(Fragments[CurrentFragmentIndex]))
			{
				UE_LOG(LogOpenMetroidvania, Error,
					TEXT("Fragment event '%s' has an invalid fragment at index %d; skipping it."),
					*GetName(), CurrentFragmentIndex);
			}
		}
		while (!IsValid(Fragments[CurrentFragmentIndex]));

		UTriggerFragment* Fragment = Fragments[CurrentFragmentIndex];
		const FTriggerFragmentContext Context{this, ActivePawn};
		Fragment->Execute(
			Context,
			FOnTriggerFragmentCompleted::CreateUObject(
				this,
				&AFragmentEventActor::HandleFragmentCompleted,
				ActiveRunId,
				CurrentFragmentIndex));

		if (Fragment->IsExecuting())
		{
			return;
		}
	}
	while (bAdvanceRequested && bIsRunning);
}

void AFragmentEventActor::HandleFragmentCompleted(const ETriggerFragmentResult Result,
	const FString& ErrorMessage, const uint32 RunId, const int32 FragmentIndex)
{
	if (!bIsRunning || RunId != ActiveRunId || FragmentIndex != CurrentFragmentIndex)
	{
		return;
	}

	if (Result == ETriggerFragmentResult::Cancelled)
	{
		FinishRun();
		return;
	}

	if (Result == ETriggerFragmentResult::Failed)
	{
		const UTriggerFragment* Fragment = Fragments.IsValidIndex(FragmentIndex) ? Fragments[FragmentIndex] : nullptr;
		UE_LOG(LogOpenMetroidvania, Error,
			TEXT("Fragment %d (%s) on event '%s' failed: %s Continuing with the next fragment."),
			FragmentIndex,
			Fragment ? *Fragment->GetClass()->GetName() : TEXT("Invalid"),
			*GetName(),
			ErrorMessage.IsEmpty() ? TEXT("No error details were provided.") : *ErrorMessage);
	}

	AdvanceSequence();
}

void AFragmentEventActor::FinishRun()
{
	bIsRunning = false;
	bAdvanceRequested = false;
	CurrentFragmentIndex = INDEX_NONE;
	ActivePawn.Reset();
}

void AFragmentEventActor::CancelRun()
{
	if (!bIsRunning)
	{
		return;
	}

	bIsRunning = false;
	bAdvanceRequested = false;
	++ActiveRunId;

	if (Fragments.IsValidIndex(CurrentFragmentIndex) && IsValid(Fragments[CurrentFragmentIndex]))
	{
		Fragments[CurrentFragmentIndex]->Cancel();
	}

	CurrentFragmentIndex = INDEX_NONE;
	ActivePawn.Reset();
}
