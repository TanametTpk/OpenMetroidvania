#pragma once

#include "CoreMinimal.h"
#include "TriggerSystem/TriggerFragment.h"
#include "DialogueTriggerFragment.generated.h"

class UDialogueSubsystem;

/** Starts a file-based dialogue through the dialogue subsystem. */
UCLASS(DisplayName="Play Dialogue")
class OPENMETROIDVANIA_API UDialogueTriggerFragment final : public UTriggerFragment
{
	GENERATED_BODY()

protected:
	virtual void ExecuteFragment(const FTriggerFragmentContext& Context) override;
	virtual void CancelFragment() override;

private:
	UFUNCTION()
	void HandleDialogueEnded(FString DialogueId);

	void UnbindDialogue();

	UPROPERTY(EditAnywhere, Category="Dialogue")
	FString DialogueFileId;

	UPROPERTY(EditAnywhere, Category="Dialogue")
	bool bWaitForCompletion = true;

	UPROPERTY(Transient)
	TObjectPtr<UDialogueSubsystem> ActiveDialogueSubsystem;
};
