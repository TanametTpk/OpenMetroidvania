#pragma once

#include "CoreMinimal.h"
#include "DialogueSystemTypes.generated.h"

/** One speaker/text entry loaded from a dialogue script. */
USTRUCT(BlueprintType)
struct OPENMETROIDVANIA_API FDialogueLine
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Dialogue")
	FText Speaker;

	UPROPERTY(BlueprintReadOnly, Category="Dialogue")
	FText Text;
};
