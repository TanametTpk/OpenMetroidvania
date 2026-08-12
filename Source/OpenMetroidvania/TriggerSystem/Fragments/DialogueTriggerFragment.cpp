#include "TriggerSystem/Fragments/DialogueTriggerFragment.h"

#include "DialogueSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

void UDialogueTriggerFragment::ExecuteFragment(const FTriggerFragmentContext& Context)
{
	if (DialogueFileId.TrimStartAndEnd().IsEmpty())
	{
		Fail(TEXT("Dialogue File Id cannot be empty."));
		return;
	}

	UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UDialogueSubsystem* DialogueSubsystem = GameInstance ? GameInstance->GetSubsystem<UDialogueSubsystem>() : nullptr;
	if (!DialogueSubsystem)
	{
		Fail(TEXT("The dialogue subsystem is not available."));
		return;
	}

	if (bWaitForCompletion)
	{
		ActiveDialogueSubsystem = DialogueSubsystem;
		DialogueSubsystem->OnDialogueEnded.AddDynamic(this, &UDialogueTriggerFragment::HandleDialogueEnded);
	}

	if (!DialogueSubsystem->PlayFile(DialogueFileId))
	{
		UnbindDialogue();
		Fail(FString::Printf(TEXT("Dialogue '%s' could not be started."), *DialogueFileId));
		return;
	}

	if (!bWaitForCompletion)
	{
		Succeed();
	}
}

void UDialogueTriggerFragment::CancelFragment()
{
	UnbindDialogue();
}

void UDialogueTriggerFragment::HandleDialogueEnded(FString DialogueId)
{
	UnbindDialogue();
	Succeed();
}

void UDialogueTriggerFragment::UnbindDialogue()
{
	if (ActiveDialogueSubsystem)
	{
		ActiveDialogueSubsystem->OnDialogueEnded.RemoveDynamic(this, &UDialogueTriggerFragment::HandleDialogueEnded);
		ActiveDialogueSubsystem = nullptr;
	}
}
