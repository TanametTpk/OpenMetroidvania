#include "TriggerSystem/Fragments/ScreenFadeTriggerFragment.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

void UScreenFadeTriggerFragment::ExecuteFragment(const FTriggerFragmentContext& Context)
{
	APawn* TriggeringPawn = Context.TriggeringPawn.Get();
	APlayerController* PlayerController = TriggeringPawn
		? Cast<APlayerController>(TriggeringPawn->GetController())
		: nullptr;
	APlayerCameraManager* CameraManager = PlayerController ? PlayerController->PlayerCameraManager : nullptr;
	if (!CameraManager)
	{
		Fail(TEXT("The triggering pawn must have a player controller with a camera manager."));
		return;
	}

	ActiveCameraManager = CameraManager;
	const bool bIsFadeOut = Direction == ETriggerScreenFadeDirection::FadeOut;
	const float FromAlpha = bIsFadeOut ? 0.0f : 1.0f;
	const float ToAlpha = bIsFadeOut ? 1.0f : 0.0f;

	if (DurationSeconds <= 0.0f)
	{
		if (bIsFadeOut)
		{
			CameraManager->SetManualCameraFade(ToAlpha, FadeColor, bFadeAudio);
		}
		else
		{
			CameraManager->StopCameraFade();
		}

		ActiveCameraManager.Reset();
		Succeed();
		return;
	}

	CameraManager->StartCameraFade(
		FromAlpha,
		ToAlpha,
		DurationSeconds,
		FadeColor,
		bFadeAudio,
		bIsFadeOut);

	UWorld* World = GetWorld();
	if (!World)
	{
		CameraManager->StopCameraFade();
		ActiveCameraManager.Reset();
		Fail(TEXT("A valid world is required to run a screen fade."));
		return;
	}

	World->GetTimerManager().SetTimer(
		FadeTimerHandle,
		this,
		&UScreenFadeTriggerFragment::HandleFadeFinished,
		DurationSeconds,
		false);
}

void UScreenFadeTriggerFragment::CancelFragment()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FadeTimerHandle);
	}
	FadeTimerHandle.Invalidate();

	if (ActiveCameraManager.IsValid())
	{
		ActiveCameraManager->StopCameraFade();
	}
	ActiveCameraManager.Reset();
}

void UScreenFadeTriggerFragment::HandleFadeFinished()
{
	FadeTimerHandle.Invalidate();
	ActiveCameraManager.Reset();
	Succeed();
}
