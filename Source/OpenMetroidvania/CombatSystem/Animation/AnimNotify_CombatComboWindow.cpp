// Copyright Epic Games, Inc. All Rights Reserved.

#include "AnimNotify_CombatComboWindow.h"

#include "MeleeCombatComponent.h"
#include "Components/SkeletalMeshComponent.h"

void UAnimNotify_CombatComboWindow::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr)
	{
		if (UMeleeCombatComponent* Combat = Owner->FindComponentByClass<UMeleeCombatComponent>())
		{
			Combat->CheckComboWindow();
		}
	}
}

FString UAnimNotify_CombatComboWindow::GetNotifyName_Implementation() const
{
	return TEXT("Combat Combo Window");
}
