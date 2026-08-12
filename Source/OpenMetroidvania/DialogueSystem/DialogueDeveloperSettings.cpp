#include "DialogueDeveloperSettings.h"

#include "DialogueWidget.h"

UDialogueDeveloperSettings::UDialogueDeveloperSettings()
{
	DialogueRootDirectory.Path = TEXT("Dialogues");
	DialogueWidgetClass = TSoftClassPtr<UDialogueWidget>(FSoftObjectPath(TEXT("/Game/Dialogue/UI/UI_Dialogue.UI_Dialogue_C")));
}
