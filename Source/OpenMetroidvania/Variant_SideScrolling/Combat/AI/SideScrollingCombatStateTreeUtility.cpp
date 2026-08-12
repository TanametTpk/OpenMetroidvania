// Copyright Epic Games, Inc. All Rights Reserved.

#include "SideScrollingCombatStateTreeUtility.h"

#include "SideScrollingCombatEnemy.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeExecutionTypes.h"
#include "StateTreeAsyncExecutionContext.h"

bool FStateTreeSideScrollingCombatRangeCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!InstanceData.Character || !InstanceData.Target)
	{
		return false ^ bInvert;
	}

	const FVector Delta = InstanceData.Target->GetActorLocation() - InstanceData.Character->GetActorLocation();
	const bool bInRange = Delta.SizeSquared() <= FMath::Square(InstanceData.Range);
	return bInRange ^ bInvert;
}

#if WITH_EDITOR
FText FStateTreeSideScrollingCombatRangeCondition::GetDescription(
	const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup,
	EStateTreeNodeFormatting Formatting) const
{
	return FText::FromString(TEXT("<b>Target Is In Combat Range</b>"));
}
#endif

EStateTreeRunStatus FStateTreeSideScrollingMeleeAttackTask::EnterState(
	FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!InstanceData.Character || !InstanceData.Target)
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.Character->OnAttackCompleted.BindLambda(
		[WeakContext = Context.MakeWeakExecutionContext()]()
		{
			WeakContext.FinishTask(EStateTreeFinishTaskType::Succeeded);
		});

	if (!InstanceData.Character->StartMeleeAttack(InstanceData.Target))
	{
		InstanceData.Character->OnAttackCompleted.Unbind();
		return EStateTreeRunStatus::Failed;
	}

	return EStateTreeRunStatus::Running;
}

void FStateTreeSideScrollingMeleeAttackTask::ExitState(
	FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.Character)
	{
		InstanceData.Character->OnAttackCompleted.Unbind();
	}
}

#if WITH_EDITOR
FText FStateTreeSideScrollingMeleeAttackTask::GetDescription(
	const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup,
	EStateTreeNodeFormatting Formatting) const
{
	return FText::FromString(TEXT("<b>Side Scroller Melee Attack</b>"));
}
#endif
