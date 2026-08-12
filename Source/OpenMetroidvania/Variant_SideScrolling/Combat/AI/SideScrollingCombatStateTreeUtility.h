// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StateTreeConditionBase.h"
#include "StateTreeTaskBase.h"
#include "SideScrollingCombatStateTreeUtility.generated.h"

class ASideScrollingCombatEnemy;

USTRUCT()
struct FStateTreeSideScrollingCombatRangeInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Context")
	TObjectPtr<AActor> Character;

	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<AActor> Target;

	UPROPERTY(EditAnywhere, Category="Parameter", meta=(ClampMin=0, Units="cm"))
	float Range = 150.0f;
};

USTRUCT(DisplayName="Target Is In Combat Range")
struct FStateTreeSideScrollingCombatRangeCondition : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Condition")
	bool bInvert = false;

	using FInstanceDataType = FStateTreeSideScrollingCombatRangeInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
		const IStateTreeBindingLookup& BindingLookup,
		EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif
};

USTRUCT()
struct FStateTreeSideScrollingMeleeAttackInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Context")
	TObjectPtr<ASideScrollingCombatEnemy> Character;

	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<AActor> Target;
};

USTRUCT(meta=(DisplayName="Side Scroller Melee Attack", Category="Side Scrolling|Combat"))
struct FStateTreeSideScrollingMeleeAttackTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	FStateTreeSideScrollingMeleeAttackTask()
	{
		bShouldCallTick = false;
		bShouldStateChangeOnReselect = false;
	}

	using FInstanceDataType = FStateTreeSideScrollingMeleeAttackInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context,
		const FStateTreeTransitionResult& Transition) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context,
		const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
		const IStateTreeBindingLookup& BindingLookup,
		EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif
};
