#include "TriggerSystem/Fragments/LevelSequenceTriggerFragment.h"

#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"

void ULevelSequenceTriggerFragment::ExecuteFragment(const FTriggerFragmentContext& Context)
{
	if (!LevelSequence)
	{
		Fail(TEXT("A Level Sequence asset must be assigned."));
		return;
	}

	if (bWaitForCompletion && PlaybackSettings.LoopCount.Value < 0)
	{
		Fail(TEXT("Wait For Completion cannot be used with infinite sequence looping."));
		return;
	}

	if (bWaitForCompletion && FMath::IsNearlyZero(PlaybackSettings.PlayRate))
	{
		Fail(TEXT("Wait For Completion requires a non-zero sequence play rate."));
		return;
	}

	FString ErrorMessage;
	if (!EnsureSequencePlayer(ErrorMessage))
	{
		Fail(MoveTemp(ErrorMessage));
		return;
	}

	// Stop moves the cursor to the end; Play then deterministically rewinds and starts again.
	if (SequencePlayer->IsPlaying())
	{
		SequencePlayer->Stop();
	}
	SequencePlayer->Play();
	if (bWaitForCompletion && IsExecuting() && !SequencePlayer->IsPlaying())
	{
		Fail(TEXT("The Level Sequence player could not start playback."));
		return;
	}

	if (!bWaitForCompletion)
	{
		Succeed();
	}
}

void ULevelSequenceTriggerFragment::CancelFragment()
{
	if (SequencePlayer && SequencePlayer->IsPlaying())
	{
		SequencePlayer->Stop();
	}
}

void ULevelSequenceTriggerFragment::ShutdownFragment()
{
	ReleaseSequencePlayer();
}

void ULevelSequenceTriggerFragment::HandleSequenceFinished()
{
	if (bWaitForCompletion && IsExecuting())
	{
		Succeed();
	}
}

bool ULevelSequenceTriggerFragment::EnsureSequencePlayer(FString& OutError)
{
	if (IsValid(SequencePlayer) && IsValid(SequenceActor))
	{
		return true;
	}

	ReleaseSequencePlayer();

	FMovieSceneSequencePlaybackSettings Settings = PlaybackSettings;
	Settings.bAutoPlay = false;
	ALevelSequenceActor* NewSequenceActor = nullptr;
	SequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(
		this,
		LevelSequence.Get(),
		Settings,
		NewSequenceActor);
	SequenceActor = NewSequenceActor;
	if (!SequencePlayer || !SequenceActor)
	{
		SequencePlayer = nullptr;
		SequenceActor = nullptr;
		OutError = TEXT("The Level Sequence player could not be created.");
		return false;
	}

	SequencePlayer->OnFinished.AddDynamic(this, &ULevelSequenceTriggerFragment::HandleSequenceFinished);
	return true;
}

void ULevelSequenceTriggerFragment::ReleaseSequencePlayer()
{
	if (SequencePlayer)
	{
		SequencePlayer->OnFinished.RemoveDynamic(this, &ULevelSequenceTriggerFragment::HandleSequenceFinished);
		if (SequencePlayer->IsPlaying())
		{
			SequencePlayer->Stop();
		}
		SequencePlayer = nullptr;
	}

	if (SequenceActor)
	{
		SequenceActor->Destroy();
		SequenceActor = nullptr;
	}
}
