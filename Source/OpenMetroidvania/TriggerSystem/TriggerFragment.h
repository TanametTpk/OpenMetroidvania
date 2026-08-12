#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "TriggerFragment.generated.h"

class AFragmentEventActor;
class APawn;

/** Runtime context supplied to every fragment event execution. */
struct OPENMETROIDVANIA_API FTriggerFragmentContext
{
	TWeakObjectPtr<AFragmentEventActor> EventActor;
	TWeakObjectPtr<APawn> TriggeringPawn;
};

enum class ETriggerFragmentResult : uint8
{
	Succeeded,
	Failed,
	Cancelled
};

DECLARE_DELEGATE_TwoParams(FOnTriggerFragmentCompleted, ETriggerFragmentResult, const FString&);

/**
 * One configurable command in a fragment event.
 * Native subclasses implement ExecuteFragment and must eventually call Succeed or Fail.
 */
UCLASS(Abstract, BlueprintType, NotBlueprintable, EditInlineNew, DefaultToInstanced)
class OPENMETROIDVANIA_API UTriggerFragment : public UObject
{
	GENERATED_BODY()

public:
	void Execute(const FTriggerFragmentContext& Context, FOnTriggerFragmentCompleted Completion);
	void Cancel();
	void Shutdown();

	bool IsExecuting() const { return bIsExecuting; }
	const FTriggerFragmentContext& GetExecutionContext() const { return ExecutionContext; }

	virtual UWorld* GetWorld() const override;

protected:
	virtual void ExecuteFragment(const FTriggerFragmentContext& Context) PURE_VIRTUAL(UTriggerFragment::ExecuteFragment, );
	virtual void CancelFragment() {}
	virtual void ShutdownFragment() {}

	void Succeed();
	void Fail(FString ErrorMessage);

private:
	void Finish(ETriggerFragmentResult Result, FString ErrorMessage);

	bool bIsExecuting = false;
	FTriggerFragmentContext ExecutionContext;
	FOnTriggerFragmentCompleted CompletionDelegate;
};
