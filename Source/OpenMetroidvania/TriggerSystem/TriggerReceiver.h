#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "TriggerReceiver.generated.h"

class APawn;

/** Blueprint-visible information supplied when a trigger receiver is invoked. */
USTRUCT(BlueprintType)
struct OPENMETROIDVANIA_API FTriggerReceiverContext
{
	GENERATED_BODY()

	/** Actor that initiated the trigger request. */
	UPROPERTY(BlueprintReadOnly, Category="Trigger")
	TObjectPtr<AActor> TriggerSource;

	/** Player-controlled pawn that entered the trigger volume. */
	UPROPERTY(BlueprintReadOnly, Category="Trigger")
	TObjectPtr<APawn> TriggeringPawn;
};

/** Contract for actors that can receive a targeted request from the trigger system. */
UINTERFACE(BlueprintType)
class OPENMETROIDVANIA_API UTriggerReceiver : public UInterface
{
	GENERATED_BODY()
};

class OPENMETROIDVANIA_API ITriggerReceiver
{
	GENERATED_BODY()

public:
	/** Handles a fire-and-forget trigger request. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Trigger")
	void ReceiveTrigger(const FTriggerReceiverContext& Context);
};
