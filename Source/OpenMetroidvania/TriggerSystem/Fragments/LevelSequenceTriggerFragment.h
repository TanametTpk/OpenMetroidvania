#pragma once

#include "CoreMinimal.h"
#include "MovieSceneSequencePlaybackSettings.h"
#include "TriggerSystem/TriggerFragment.h"
#include "LevelSequenceTriggerFragment.generated.h"

class ALevelSequenceActor;
class ULevelSequence;
class ULevelSequencePlayer;

/** Plays a Level Sequence asset using a volume-owned transient sequence actor. */
UCLASS(DisplayName="Play Level Sequence")
class OPENMETROIDVANIA_API ULevelSequenceTriggerFragment final : public UTriggerFragment
{
	GENERATED_BODY()

protected:
	virtual void ExecuteFragment(const FTriggerFragmentContext& Context) override;
	virtual void CancelFragment() override;
	virtual void ShutdownFragment() override;

private:
	UFUNCTION()
	void HandleSequenceFinished();

	bool EnsureSequencePlayer(FString& OutError);
	void ReleaseSequencePlayer();

	UPROPERTY(EditAnywhere, Category="Sequence")
	TObjectPtr<ULevelSequence> LevelSequence;

	UPROPERTY(EditAnywhere, Category="Sequence", meta=(ShowOnlyInnerProperties))
	FMovieSceneSequencePlaybackSettings PlaybackSettings;

	UPROPERTY(EditAnywhere, Category="Sequence")
	bool bWaitForCompletion = true;

	UPROPERTY(Transient)
	TObjectPtr<ULevelSequencePlayer> SequencePlayer;

	UPROPERTY(Transient)
	TObjectPtr<ALevelSequenceActor> SequenceActor;
};
