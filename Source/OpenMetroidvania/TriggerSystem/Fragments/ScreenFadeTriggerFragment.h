#pragma once

#include "CoreMinimal.h"
#include "TimerManager.h"
#include "TriggerSystem/TriggerFragment.h"
#include "ScreenFadeTriggerFragment.generated.h"

class APlayerCameraManager;

/** The direction in which a screen fade changes the amount of black on screen. */
UENUM(BlueprintType)
enum class ETriggerScreenFadeDirection : uint8
{
	FadeOut UMETA(DisplayName="Fade Out (To Black)"),
	FadeIn UMETA(DisplayName="Fade In (From Black)")
};

/** Fades the triggering player's screen to or from black. */
UCLASS(DisplayName="Screen Fade")
class OPENMETROIDVANIA_API UScreenFadeTriggerFragment final : public UTriggerFragment
{
	GENERATED_BODY()

public:
	void SetDirection(const ETriggerScreenFadeDirection InDirection) { Direction = InDirection; }
	ETriggerScreenFadeDirection GetDirection() const { return Direction; }

	void SetDurationSeconds(const float InDurationSeconds) { DurationSeconds = FMath::Max(0.0f, InDurationSeconds); }
	float GetDurationSeconds() const { return DurationSeconds; }

protected:
	virtual void ExecuteFragment(const FTriggerFragmentContext& Context) override;
	virtual void CancelFragment() override;

private:
	void HandleFadeFinished();

	UPROPERTY(EditAnywhere, Category="Fade")
	ETriggerScreenFadeDirection Direction = ETriggerScreenFadeDirection::FadeOut;

	UPROPERTY(EditAnywhere, Category="Fade", meta=(ClampMin="0.0", UIMin="0.0", Units="s"))
	float DurationSeconds = 1.0f;

	UPROPERTY(EditAnywhere, Category="Fade")
	FLinearColor FadeColor = FLinearColor::Black;

	UPROPERTY(EditAnywhere, Category="Fade")
	bool bFadeAudio = false;

	UPROPERTY(Transient)
	TWeakObjectPtr<APlayerCameraManager> ActiveCameraManager;

	FTimerHandle FadeTimerHandle;
};
