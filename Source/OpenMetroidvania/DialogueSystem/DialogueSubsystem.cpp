#include "DialogueSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Components/InputComponent.h"
#include "DialogueDeveloperSettings.h"
#include "DialogueParser.h"
#include "DialogueWidget.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "OpenMetroidvania.h"

void UDialogueSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	WorldCleanupHandle = FWorldDelegates::OnWorldCleanup.AddUObject(this, &UDialogueSubsystem::HandleWorldCleanup);
}

void UDialogueSubsystem::Deinitialize()
{
	FWorldDelegates::OnWorldCleanup.Remove(WorldCleanupHandle);
	StopPlayback();
	Super::Deinitialize();
}

bool UDialogueSubsystem::PlayFile(const FString& FileName)
{
	FString DialogueId;
	FString ErrorMessage;
	if (!FDialogueParser::NormalizeDialogueId(FileName, DialogueId, ErrorMessage))
	{
		return FailPlay(FileName, ErrorMessage);
	}
	if (IsDialoguePlaying())
	{
		return FailPlay(DialogueId, TEXT("Another dialogue is already playing."));
	}

	FString FilePath;
	if (!ResolveFilePath(DialogueId, FilePath, ErrorMessage))
	{
		return FailPlay(DialogueId, ErrorMessage);
	}

	TArray<uint8> FileBytes;
	if (!FFileHelper::LoadFileToArray(FileBytes, *FilePath))
	{
		return FailPlay(DialogueId, FString::Printf(TEXT("Could not read dialogue file '%s'."), *FilePath));
	}

	FString Source;
	if (!FDialogueParser::DecodeUtf8(FileBytes, Source, ErrorMessage))
	{
		return FailPlay(DialogueId, ErrorMessage);
	}

	TArray<FDialogueLine> ParsedLines;
	if (!FDialogueParser::Parse(Source, ParsedLines, ErrorMessage))
	{
		return FailPlay(DialogueId, ErrorMessage);
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!IsValid(PlayerController) || !PlayerController->IsLocalPlayerController())
	{
		return FailPlay(DialogueId, TEXT("Local player zero is not available."));
	}

	const UDialogueDeveloperSettings* Settings = GetDefault<UDialogueDeveloperSettings>();
	UClass* WidgetClass = Settings->DialogueWidgetClass.LoadSynchronous();
	if (!WidgetClass || !WidgetClass->IsChildOf(UDialogueWidget::StaticClass()))
	{
		return FailPlay(DialogueId, TEXT("Dialogue Widget Class is missing or invalid in Project Settings."));
	}

	UDialogueWidget* NewWidget = CreateWidget<UDialogueWidget>(PlayerController, WidgetClass);
	if (!NewWidget)
	{
		return FailPlay(DialogueId, TEXT("Could not create the configured dialogue widget."));
	}
	if (!InstallModalInput(PlayerController))
	{
		NewWidget->RemoveFromParent();
		return FailPlay(DialogueId, TEXT("Could not install modal dialogue input."));
	}

	DialogueWidget = NewWidget;
	ActivePlayerController = PlayerController;
	ActiveLines = MoveTemp(ParsedLines);
	ActiveDialogueId = DialogueId;
	CurrentLineIndex = 0;

	DialogueWidget->AddToPlayerScreen(100);
	ShowCurrentLine();
	return true;
}

bool UDialogueSubsystem::IsDialoguePlaying() const
{
	return CurrentLineIndex != INDEX_NONE;
}

void UDialogueSubsystem::AdvanceDialogue()
{
	if (!IsDialoguePlaying() || !DialogueWidget)
	{
		return;
	}

	if (!DialogueWidget->IsLineFullyRevealed())
	{
		DialogueWidget->RevealLine();
		return;
	}

	if (++CurrentLineIndex < ActiveLines.Num())
	{
		ShowCurrentLine();
		return;
	}

	const FString CompletedDialogueId = ActiveDialogueId;
	StopPlayback();
	OnDialogueEnded.Broadcast(CompletedDialogueId);
}

bool UDialogueSubsystem::FailPlay(const FString& DialogueId, const FString& ErrorMessage)
{
	UE_LOG(LogOpenMetroidvania, Error, TEXT("Dialogue '%s' failed: %s"), *DialogueId, *ErrorMessage);
	OnDialogueFailed.Broadcast(DialogueId, ErrorMessage);
	return false;
}

bool UDialogueSubsystem::ResolveFilePath(const FString& DialogueId, FString& OutFilePath, FString& OutError) const
{
	const UDialogueDeveloperSettings* Settings = GetDefault<UDialogueDeveloperSettings>();
	FString RootDirectory = Settings->DialogueRootDirectory.Path.TrimStartAndEnd();
	RootDirectory.ReplaceInline(TEXT("\\"), TEXT("/"));
	if (RootDirectory.IsEmpty() || !FPaths::IsRelative(RootDirectory))
	{
		OutError = TEXT("Dialogue Root Directory must be a non-empty Content-relative directory.");
		return false;
	}

	FString AbsoluteContentDirectory = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir());
	FString AbsoluteRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir(), RootDirectory);
	FPaths::NormalizeDirectoryName(AbsoluteContentDirectory);
	FPaths::NormalizeDirectoryName(AbsoluteRoot);
	if (AbsoluteRoot != AbsoluteContentDirectory
		&& !AbsoluteRoot.StartsWith(AbsoluteContentDirectory + TEXT("/"), ESearchCase::IgnoreCase))
	{
		OutError = TEXT("Dialogue Root Directory must remain inside the project's Content directory.");
		return false;
	}

	OutFilePath = FPaths::ConvertRelativePathToFull(AbsoluteRoot, DialogueId + TEXT(".txt"));

	FString NormalizedRoot = AbsoluteRoot;
	FPaths::NormalizeDirectoryName(NormalizedRoot);
	FPaths::NormalizeFilename(OutFilePath);
	if (!OutFilePath.StartsWith(NormalizedRoot + TEXT("/"), ESearchCase::IgnoreCase))
	{
		OutError = TEXT("Resolved dialogue file is outside the configured dialogue folder.");
		return false;
	}

	if (!FPaths::FileExists(OutFilePath))
	{
		OutError = FString::Printf(TEXT("Dialogue file does not exist: '%s'."), *OutFilePath);
		return false;
	}
	return true;
}

bool UDialogueSubsystem::InstallModalInput(APlayerController* PlayerController)
{
	DialogueInputComponent = NewObject<UInputComponent>(PlayerController, TEXT("DialogueInputComponent"));
	if (!DialogueInputComponent)
	{
		return false;
	}

	DialogueInputComponent->Priority = 10000;
	DialogueInputComponent->bBlockInput = true;
	DialogueInputComponent->RegisterComponent();

	const TArray<FKey> AdvanceKeys = {
		EKeys::LeftMouseButton,
		EKeys::Enter,
		EKeys::SpaceBar,
		EKeys::Gamepad_FaceButton_Bottom
	};
	for (const FKey& Key : AdvanceKeys)
	{
		FInputKeyBinding& Binding = DialogueInputComponent->BindKey(Key, IE_Pressed, this, &UDialogueSubsystem::AdvanceDialogue);
		Binding.bConsumeInput = true;
	}

	PlayerController->PushInputComponent(DialogueInputComponent);
	return true;
}

void UDialogueSubsystem::ShowCurrentLine()
{
	check(DialogueWidget && ActiveLines.IsValidIndex(CurrentLineIndex));
	const FDialogueLine& Line = ActiveLines[CurrentLineIndex];
	DialogueWidget->BeginLine(Line.Speaker, Line.Text, GetDefault<UDialogueDeveloperSettings>()->CharactersPerSecond);
}

void UDialogueSubsystem::StopPlayback()
{
	if (DialogueInputComponent)
	{
		if (APlayerController* PlayerController = ActivePlayerController.Get())
		{
			PlayerController->PopInputComponent(DialogueInputComponent);
		}
		DialogueInputComponent->DestroyComponent();
		DialogueInputComponent = nullptr;
	}

	if (DialogueWidget)
	{
		DialogueWidget->RemoveFromParent();
		DialogueWidget = nullptr;
	}

	ActivePlayerController.Reset();
	ActiveLines.Reset();
	ActiveDialogueId.Reset();
	CurrentLineIndex = INDEX_NONE;
}

void UDialogueSubsystem::HandleWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources)
{
	if (IsDialoguePlaying() && ActivePlayerController.IsValid() && ActivePlayerController->GetWorld() == World)
	{
		StopPlayback();
	}
}
