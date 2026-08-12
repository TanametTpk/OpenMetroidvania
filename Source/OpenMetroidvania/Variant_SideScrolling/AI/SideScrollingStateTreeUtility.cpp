// Copyright Epic Games, Inc. All Rights Reserved.


#include "SideScrollingStateTreeUtility.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeExecutionTypes.h"
#include "AIController.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	void UpdatePlayerTarget(FStateTreeGetPlayerInstanceData& InstanceData)
	{
		InstanceData.TargetPlayer = nullptr;
		InstanceData.bValidTarget = false;

		UObject* WorldContext = InstanceData.Controller.Get();
		if (!WorldContext)
		{
			WorldContext = InstanceData.NPC.Get();
		}

		if (!InstanceData.NPC || !WorldContext)
		{
			return;
		}

		APawn* SelectedTarget = nullptr;
		float ClosestDistanceSquared = TNumericLimits<float>::Max();
		const int32 NumPlayers = UGameplayStatics::GetNumLocalPlayerControllers(WorldContext);

		for (int32 PlayerIndex = 0; PlayerIndex < NumPlayers; ++PlayerIndex)
		{
			if (APawn* Current = UGameplayStatics::GetPlayerPawn(WorldContext, PlayerIndex))
			{
				const float DistanceSquared =
					FVector::DistSquared(Current->GetActorLocation(), InstanceData.NPC->GetActorLocation());
				if (!SelectedTarget || DistanceSquared < ClosestDistanceSquared)
				{
					SelectedTarget = Current;
					ClosestDistanceSquared = DistanceSquared;
				}
			}
		}

		InstanceData.TargetPlayer = SelectedTarget;
		InstanceData.bValidTarget = SelectedTarget
			&& ClosestDistanceSquared < FMath::Square(InstanceData.RangeMax);
	}
}

EStateTreeRunStatus FStateTreeGetPlayerTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	UpdatePlayerTarget(InstanceData);

	if (InstanceData.bContinuous)
	{
		return EStateTreeRunStatus::Running;
	}
	return InstanceData.bValidTarget ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Failed;
}

EStateTreeRunStatus FStateTreeGetPlayerTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	UpdatePlayerTarget(InstanceData);
	return InstanceData.bContinuous
		? EStateTreeRunStatus::Running
		: (InstanceData.bValidTarget ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Failed);
}

#if WITH_EDITOR
FText FStateTreeGetPlayerTask::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting /*= EStateTreeNodeFormatting::Text*/) const
{
	return FText::FromString("<b>Get Player</b>");
}
#endif // WITH_EDITOR
