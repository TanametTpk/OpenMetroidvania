// Copyright Epic Games, Inc. All Rights Reserved.

#include "CombatDamageFlashComponent.h"

#include "Components/MeshComponent.h"
#include "Engine/World.h"
#include "HealthComponent.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

UCombatDamageFlashComponent::UCombatDamageFlashComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultFlashMaterial(
		TEXT("/Game/Variant_SideScrolling/Combat/Materials/M_CombatDamageFlash.M_CombatDamageFlash"));
	if (DefaultFlashMaterial.Succeeded())
	{
		FlashMaterial = DefaultFlashMaterial.Object;
	}
}

void UCombatDamageFlashComponent::BeginPlay()
{
	Super::BeginPlay();

	CacheOwnerMeshes();
	HealthComponent = GetOwner() ? GetOwner()->FindComponentByClass<UHealthComponent>() : nullptr;
	if (HealthComponent)
	{
		HealthComponent->OnDamaged.AddDynamic(this, &UCombatDamageFlashComponent::HandleDamaged);
	}
}

void UCombatDamageFlashComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(FlashTimer);
	}
	RestoreOverlayMaterials();

	if (HealthComponent)
	{
		HealthComponent->OnDamaged.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void UCombatDamageFlashComponent::PlayDamageFlash()
{
	if (!FlashMaterial || !GetWorld())
	{
		return;
	}

	if (OwnerMeshes.IsEmpty())
	{
		CacheOwnerMeshes();
	}

	for (UMeshComponent* Mesh : OwnerMeshes)
	{
		if (IsValid(Mesh))
		{
			Mesh->SetOverlayMaterial(FlashMaterial);
		}
	}

	bFlashActive = true;
	GetWorld()->GetTimerManager().SetTimer(
		FlashTimer, this, &UCombatDamageFlashComponent::RestoreOverlayMaterials, FlashDuration, false);
}

void UCombatDamageFlashComponent::HandleDamaged(FCombatHitData HitData)
{
	PlayDamageFlash();
}

void UCombatDamageFlashComponent::CacheOwnerMeshes()
{
	OwnerMeshes.Reset();
	OriginalOverlayMaterials.Reset();

	if (!GetOwner())
	{
		return;
	}

	TArray<UMeshComponent*> Meshes;
	GetOwner()->GetComponents<UMeshComponent>(Meshes);
	for (UMeshComponent* Mesh : Meshes)
	{
		if (IsValid(Mesh))
		{
			OwnerMeshes.Add(Mesh);
			OriginalOverlayMaterials.Add(Mesh->GetOverlayMaterial());
		}
	}
}

void UCombatDamageFlashComponent::RestoreOverlayMaterials()
{
	if (!bFlashActive)
	{
		return;
	}

	for (int32 Index = 0; Index < OwnerMeshes.Num(); ++Index)
	{
		if (UMeshComponent* Mesh = OwnerMeshes[Index])
		{
			UMaterialInterface* OriginalMaterial = OriginalOverlayMaterials.IsValidIndex(Index)
				? OriginalOverlayMaterials[Index].Get()
				: nullptr;
			Mesh->SetOverlayMaterial(OriginalMaterial);
		}
	}

	bFlashActive = false;
}
