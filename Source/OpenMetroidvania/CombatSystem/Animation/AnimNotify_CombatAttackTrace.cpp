// Copyright Epic Games, Inc. All Rights Reserved.

#include "AnimNotify_CombatAttackTrace.h"

#include "MeleeCombatComponent.h"
#include "Components/SkeletalMeshComponent.h"

void UAnimNotify_CombatAttackTrace::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr)
	{
		if (UMeleeCombatComponent* Combat = Owner->FindComponentByClass<UMeleeCombatComponent>())
		{
			Combat->PerformAttackTrace(AttackBoneName);
		}
	}
}

FString UAnimNotify_CombatAttackTrace::GetNotifyName_Implementation() const
{
	return TEXT("Combat Attack Trace");
}
