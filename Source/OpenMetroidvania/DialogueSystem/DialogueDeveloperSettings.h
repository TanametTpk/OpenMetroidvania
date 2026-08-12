#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DialogueDeveloperSettings.generated.h"

class UDialogueWidget;

/** Project-wide settings for loose-file dialogue playback. */
UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Dialogue"))
class OPENMETROIDVANIA_API UDialogueDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UDialogueDeveloperSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	UPROPERTY(Config, EditAnywhere, Category="Files", meta=(RelativeToGameContentDir))
	FDirectoryPath DialogueRootDirectory;

	UPROPERTY(Config, EditAnywhere, Category="Presentation", meta=(AllowedClasses="/Script/OpenMetroidvania.DialogueWidget"))
	TSoftClassPtr<UDialogueWidget> DialogueWidgetClass;

	UPROPERTY(Config, EditAnywhere, Category="Presentation", meta=(ClampMin="1.0", UIMin="1.0"))
	float CharactersPerSecond = 40.0f;
};
