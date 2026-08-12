// Copyright Epic Games, Inc. All Rights Reserved.

#include "AnimNotify_CombatChargeLoop.h"

#include "MeleeCombatComponent.h"
#include "Components/SkeletalMeshComponent.h"

void UAnimNotify_CombatChargeLoop::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr)
	{
		if (UMeleeCombatComponent* Combat = Owner->FindComponentByClass<UMeleeCombatComponent>())
		{
			Combat->CheckChargeLoop();
		}
	}
}

FString UAnimNotify_CombatChargeLoop::GetNotifyName_Implementation() const
{
	return TEXT("Combat Charge Loop");
}
