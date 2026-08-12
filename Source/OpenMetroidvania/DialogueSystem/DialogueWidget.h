#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DialogueWidget.generated.h"

class UTextBlock;

/** Blueprint-skinnable dialogue presentation with native Unicode-safe typewriter logic. */
UCLASS(Abstract, Blueprintable)
class OPENMETROIDVANIA_API UDialogueWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void BeginLine(const FText& Speaker, const FText& Text, float InCharactersPerSecond);
	void RevealLine();
	bool IsLineFullyRevealed() const;

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> SpeakerText;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> DialogueText;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> ContinueIndicator;

private:
	void BuildCharacterBoundaries();
	void SetRevealedCharacterCount(int32 CharacterCount);

	FString FullLine;
	TArray<int32> CharacterBoundaries;
	float CharactersPerSecond = 40.0f;
	float RevealProgress = 0.0f;
	int32 RevealedCharacterCount = 0;
};
