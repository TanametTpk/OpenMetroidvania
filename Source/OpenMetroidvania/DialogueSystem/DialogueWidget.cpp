#include "DialogueWidget.h"

#include "Components/TextBlock.h"
#include "Internationalization/BreakIterator.h"

void UDialogueWidget::BeginLine(const FText& Speaker, const FText& Text, const float InCharactersPerSecond)
{
	FullLine = Text.ToString();
	CharactersPerSecond = FMath::Max(1.0f, InCharactersPerSecond);
	RevealProgress = 0.0f;
	RevealedCharacterCount = 0;
	BuildCharacterBoundaries();

	SpeakerText->SetText(Speaker);
	DialogueText->SetText(FText::GetEmpty());
	ContinueIndicator->SetVisibility(ESlateVisibility::Collapsed);

	if (CharacterBoundaries.IsEmpty())
	{
		RevealLine();
	}
}

void UDialogueWidget::RevealLine()
{
	SetRevealedCharacterCount(CharacterBoundaries.Num());
}

bool UDialogueWidget::IsLineFullyRevealed() const
{
	return RevealedCharacterCount >= CharacterBoundaries.Num();
}

void UDialogueWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (IsLineFullyRevealed())
	{
		return;
	}

	RevealProgress += InDeltaTime * CharactersPerSecond;
	SetRevealedCharacterCount(FMath::FloorToInt(RevealProgress));
}

void UDialogueWidget::BuildCharacterBoundaries()
{
	CharacterBoundaries.Reset();
	TSharedRef<IBreakIterator> Iterator = FBreakIterator::CreateCharacterBoundaryIterator();
	Iterator->SetStringRef(FullLine);
	Iterator->ResetToBeginning();
	for (int32 Boundary = Iterator->MoveToNext(); Boundary != INDEX_NONE; Boundary = Iterator->MoveToNext())
	{
		CharacterBoundaries.Add(Boundary);
	}
}

void UDialogueWidget::SetRevealedCharacterCount(const int32 CharacterCount)
{
	const int32 ClampedCount = FMath::Clamp(CharacterCount, 0, CharacterBoundaries.Num());
	if (ClampedCount == RevealedCharacterCount && !CharacterBoundaries.IsEmpty())
	{
		return;
	}

	RevealedCharacterCount = ClampedCount;
	const int32 StringLength = RevealedCharacterCount > 0 ? CharacterBoundaries[RevealedCharacterCount - 1] : 0;
	DialogueText->SetText(FText::FromString(FullLine.Left(StringLength)));

	if (IsLineFullyRevealed())
	{
		ContinueIndicator->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}
