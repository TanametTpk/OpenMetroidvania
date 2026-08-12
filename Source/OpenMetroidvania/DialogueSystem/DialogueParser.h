#pragma once

#include "CoreMinimal.h"
#include "DialogueSystemTypes.h"

/** Strict parsing and path-normalization helpers shared by runtime code and tests. */
class OPENMETROIDVANIA_API FDialogueParser
{
public:
	static bool Parse(const FString& Source, TArray<FDialogueLine>& OutLines, FString& OutError);
	static bool DecodeUtf8(const TArray<uint8>& Bytes, FString& OutSource, FString& OutError);
	static bool NormalizeDialogueId(const FString& FileName, FString& OutDialogueId, FString& OutError);

private:
	static bool ParseLine(const FString& Line, int32 LineNumber, FDialogueLine& OutLine, FString& OutError);
};
