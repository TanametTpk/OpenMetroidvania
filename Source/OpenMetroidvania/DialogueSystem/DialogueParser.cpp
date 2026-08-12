#include "DialogueParser.h"

#include "Containers/StringConv.h"
#include "Misc/Paths.h"

namespace
{
	bool IsContinuationByte(const uint8 Byte)
	{
		return Byte >= 0x80 && Byte <= 0xBF;
	}

	bool ValidateUtf8(const uint8* Data, const int32 NumBytes, FString& OutError)
	{
		for (int32 Index = 0; Index < NumBytes;)
		{
			const uint8 First = Data[Index];
			if (First == 0)
			{
				OutError = FString::Printf(TEXT("Invalid UTF-8: embedded null byte at byte %d."), Index + 1);
				return false;
			}

			if (First <= 0x7F)
			{
				++Index;
				continue;
			}

			int32 Length = 0;
			if (First >= 0xC2 && First <= 0xDF)
			{
				Length = 2;
			}
			else if (First >= 0xE0 && First <= 0xEF)
			{
				Length = 3;
			}
			else if (First >= 0xF0 && First <= 0xF4)
			{
				Length = 4;
			}
			else
			{
				OutError = FString::Printf(TEXT("Invalid UTF-8 leading byte at byte %d."), Index + 1);
				return false;
			}

			if (Index + Length > NumBytes)
			{
				OutError = FString::Printf(TEXT("Truncated UTF-8 sequence at byte %d."), Index + 1);
				return false;
			}

			for (int32 Offset = 1; Offset < Length; ++Offset)
			{
				if (!IsContinuationByte(Data[Index + Offset]))
				{
					OutError = FString::Printf(TEXT("Invalid UTF-8 continuation byte at byte %d."), Index + Offset + 1);
					return false;
				}
			}

			const uint8 Second = Data[Index + 1];
			if ((First == 0xE0 && Second < 0xA0)
				|| (First == 0xED && Second > 0x9F)
				|| (First == 0xF0 && Second < 0x90)
				|| (First == 0xF4 && Second > 0x8F))
			{
				OutError = FString::Printf(TEXT("Invalid UTF-8 code point at byte %d."), Index + 1);
				return false;
			}

			Index += Length;
		}

		return true;
	}
}

bool FDialogueParser::Parse(const FString& Source, TArray<FDialogueLine>& OutLines, FString& OutError)
{
	OutLines.Reset();
	OutError.Reset();

	TArray<FString> SourceLines;
	Source.ParseIntoArrayLines(SourceLines, false);
	for (int32 Index = 0; Index < SourceLines.Num(); ++Index)
	{
		if (SourceLines[Index].TrimStartAndEnd().IsEmpty())
		{
			continue;
		}

		FDialogueLine ParsedLine;
		if (!ParseLine(SourceLines[Index], Index + 1, ParsedLine, OutError))
		{
			OutLines.Reset();
			return false;
		}
		OutLines.Add(MoveTemp(ParsedLine));
	}

	if (OutLines.IsEmpty())
	{
		OutError = TEXT("The dialogue file contains no entries.");
		return false;
	}

	return true;
}

bool FDialogueParser::DecodeUtf8(const TArray<uint8>& Bytes, FString& OutSource, FString& OutError)
{
	OutSource.Reset();
	OutError.Reset();

	int32 Offset = 0;
	if (Bytes.Num() >= 3 && Bytes[0] == 0xEF && Bytes[1] == 0xBB && Bytes[2] == 0xBF)
	{
		Offset = 3;
	}

	const int32 NumUtf8Bytes = Bytes.Num() - Offset;
	const uint8* Utf8Data = NumUtf8Bytes > 0 ? Bytes.GetData() + Offset : nullptr;
	if (!ValidateUtf8(Utf8Data, NumUtf8Bytes, OutError))
	{
		return false;
	}

	if (NumUtf8Bytes == 0)
	{
		return true;
	}

	const FUTF8ToTCHAR Converter(reinterpret_cast<const UTF8CHAR*>(Utf8Data), NumUtf8Bytes);
	OutSource = FString(Converter.Length(), Converter.Get());
	return true;
}

bool FDialogueParser::NormalizeDialogueId(const FString& FileName, FString& OutDialogueId, FString& OutError)
{
	OutDialogueId = FileName.TrimStartAndEnd();
	OutDialogueId.ReplaceInline(TEXT("\\"), TEXT("/"));
	OutError.Reset();

	if (OutDialogueId.IsEmpty())
	{
		OutError = TEXT("Dialogue file identifier cannot be empty.");
		return false;
	}
	if (!FPaths::IsRelative(OutDialogueId))
	{
		OutError = TEXT("Dialogue file identifier must be relative to the configured dialogue folder.");
		return false;
	}

	if (OutDialogueId.EndsWith(TEXT(".txt"), ESearchCase::IgnoreCase))
	{
		OutDialogueId.LeftChopInline(4);
	}

	TArray<FString> Segments;
	OutDialogueId.ParseIntoArray(Segments, TEXT("/"), false);
	if (Segments.IsEmpty())
	{
		OutError = TEXT("Dialogue file identifier cannot be empty.");
		return false;
	}

	for (const FString& Segment : Segments)
	{
		if (Segment.IsEmpty() || Segment == TEXT(".") || Segment == TEXT(".."))
		{
			OutError = TEXT("Dialogue file identifier contains an invalid path segment.");
			return false;
		}
		if (Segment.Contains(TEXT(":")))
		{
			OutError = TEXT("Dialogue file identifier contains an invalid character.");
			return false;
		}
	}

	OutDialogueId = FString::Join(Segments, TEXT("/"));
	return true;
}

bool FDialogueParser::ParseLine(const FString& Line, const int32 LineNumber, FDialogueLine& OutLine, FString& OutError)
{
	int32 ColonIndex = INDEX_NONE;
	if (!Line.FindChar(TEXT(':'), ColonIndex))
	{
		OutError = FString::Printf(TEXT("Line %d: expected '<speaker>: \"<text>\"'."), LineNumber);
		return false;
	}

	const FString Speaker = Line.Left(ColonIndex).TrimStartAndEnd();
	if (Speaker.IsEmpty())
	{
		OutError = FString::Printf(TEXT("Line %d: speaker name cannot be empty."), LineNumber);
		return false;
	}

	const FString QuotedText = Line.Mid(ColonIndex + 1).TrimStartAndEnd();
	if (QuotedText.Len() < 2 || QuotedText[0] != TEXT('"'))
	{
		OutError = FString::Printf(TEXT("Line %d: dialogue text must begin with a double quote."), LineNumber);
		return false;
	}

	FString Text;
	bool bFoundClosingQuote = false;
	for (int32 Index = 1; Index < QuotedText.Len(); ++Index)
	{
		const TCHAR Character = QuotedText[Index];
		if (Character == TEXT('\\'))
		{
			if (Index + 1 >= QuotedText.Len())
			{
				OutError = FString::Printf(TEXT("Line %d: incomplete escape sequence."), LineNumber);
				return false;
			}

			const TCHAR EscapedCharacter = QuotedText[++Index];
			if (EscapedCharacter != TEXT('"') && EscapedCharacter != TEXT('\\'))
			{
				OutError = FString::Printf(TEXT("Line %d: only \\\" and \\\\ escape sequences are supported."), LineNumber);
				return false;
			}
			Text.AppendChar(EscapedCharacter);
			continue;
		}

		if (Character == TEXT('"'))
		{
			if (!QuotedText.Mid(Index + 1).TrimStartAndEnd().IsEmpty())
			{
				OutError = FString::Printf(TEXT("Line %d: unexpected content after the closing quote."), LineNumber);
				return false;
			}
			bFoundClosingQuote = true;
			break;
		}

		Text.AppendChar(Character);
	}

	if (!bFoundClosingQuote)
	{
		OutError = FString::Printf(TEXT("Line %d: dialogue text is missing its closing quote."), LineNumber);
		return false;
	}

	OutLine.Speaker = FText::FromString(Speaker);
	OutLine.Text = FText::FromString(Text);
	return true;
}
