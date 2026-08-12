#pragma once

#include "CoreMinimal.h"
#include "TriggerSystem/TriggerFragment.h"
#include "InvokeTriggerReceiverFragment.generated.h"

/** Invokes one explicitly selected actor through the trigger receiver interface. */
UCLASS(DisplayName="Invoke Trigger Receiver")
class OPENMETROIDVANIA_API UInvokeTriggerReceiverFragment final : public UTriggerFragment
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Trigger|Receiver")
	void SetTargetActor(AActor* InTargetActor) { TargetActor = InTargetActor; }

	UFUNCTION(BlueprintPure, Category="Trigger|Receiver")
	AActor* GetTargetActor() const { return TargetActor; }

protected:
	virtual void ExecuteFragment(const FTriggerFragmentContext& Context) override;

private:
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Receiver",
		meta=(AllowPrivateAccess="true", MustImplement="/Script/OpenMetroidvania.TriggerReceiver"))
	TObjectPtr<AActor> TargetActor;
};
