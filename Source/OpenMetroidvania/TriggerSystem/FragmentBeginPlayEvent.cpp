#include "FragmentBeginPlayEvent.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace FragmentBeginPlayEvent
{
	constexpr float PlayerWaitIntervalSeconds = 0.1f;
}

void AFragmentBeginPlayEvent::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		PlayerWaitTimerHandle = World->GetTimerManager().SetTimerForNextTick(
			FTimerDelegate::CreateUObject(this, &AFragmentBeginPlayEvent::TryStartForLocalPlayer));
	}
}

void AFragmentBeginPlayEvent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PlayerWaitTimerHandle);
	}
	PlayerWaitTimerHandle.Invalidate();

	Super::EndPlay(EndPlayReason);
}

void AFragmentBeginPlayEvent::TryStartForLocalPlayer()
{
	TryStartForPlayerPawn(UGameplayStatics::GetPlayerPawn(this, 0));
}

void AFragmentBeginPlayEvent::TryStartForPlayerPawn(APawn* PlayerPawn)
{
	if (IsValid(PlayerPawn) && PlayerPawn->IsPlayerControlled())
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(PlayerWaitTimerHandle);
		}
		PlayerWaitTimerHandle.Invalidate();
		TryStartEvent(PlayerPawn);
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			PlayerWaitTimerHandle,
			this,
			&AFragmentBeginPlayEvent::TryStartForLocalPlayer,
			FragmentBeginPlayEvent::PlayerWaitIntervalSeconds,
			false);
	}
}
