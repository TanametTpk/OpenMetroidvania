#pragma once

#include "CoreMinimal.h"
#include "TimerManager.h"
#include "TriggerSystem/TriggerFragment.h"
#include "WaitTriggerFragment.generated.h"

/** Pauses fragment execution for a fixed game-time duration. */
UCLASS(DisplayName="Wait")
class OPENMETROIDVANIA_API UWaitTriggerFragment final : public UTriggerFragment
{
	GENERATED_BODY()

public:
	void SetDurationSeconds(const float InDurationSeconds) { DurationSeconds = FMath::Max(0.0f, InDurationSeconds); }
	float GetDurationSeconds() const { return DurationSeconds; }

protected:
	virtual void ExecuteFragment(const FTriggerFragmentContext& Context) override;
	virtual void CancelFragment() override;

private:
	void HandleWaitFinished();

	UPROPERTY(EditAnywhere, Category="Wait", meta=(ClampMin="0.0", UIMin="0.0", Units="s"))
	float DurationSeconds = 1.0f;

	FTimerHandle WaitTimerHandle;
};
