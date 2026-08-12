#pragma once

#include "CoreMinimal.h"
#include "DialogueSystemTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DialogueSubsystem.generated.h"

class APlayerController;
class UDialogueWidget;
class UInputComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDialogueEnded, FString, DialogueId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDialogueFailed, FString, DialogueId, FString, ErrorMessage);

/** Loads and plays one file-based dialogue sequence at a time. */
UCLASS()
class OPENMETROIDVANIA_API UDialogueSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category="Dialogue")
	bool PlayFile(const FString& FileName);

	UFUNCTION(BlueprintPure, Category="Dialogue")
	bool IsDialoguePlaying() const;

	UFUNCTION(BlueprintCallable, Category="Dialogue")
	void AdvanceDialogue();

	UPROPERTY(BlueprintAssignable, Category="Dialogue|Events")
	FOnDialogueEnded OnDialogueEnded;

	UPROPERTY(BlueprintAssignable, Category="Dialogue|Events")
	FOnDialogueFailed OnDialogueFailed;

private:
	bool FailPlay(const FString& DialogueId, const FString& ErrorMessage);
	bool ResolveFilePath(const FString& DialogueId, FString& OutFilePath, FString& OutError) const;
	bool InstallModalInput(APlayerController* PlayerController);
	void ShowCurrentLine();
	void StopPlayback();
	void HandleWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources);

	UPROPERTY(Transient)
	TObjectPtr<UDialogueWidget> DialogueWidget;

	UPROPERTY(Transient)
	TObjectPtr<UInputComponent> DialogueInputComponent;

	TWeakObjectPtr<APlayerController> ActivePlayerController;
	TArray<FDialogueLine> ActiveLines;
	FString ActiveDialogueId;
	int32 CurrentLineIndex = INDEX_NONE;
	FDelegateHandle WorldCleanupHandle;
};
