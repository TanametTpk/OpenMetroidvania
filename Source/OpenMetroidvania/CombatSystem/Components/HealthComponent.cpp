// Copyright Epic Games, Inc. All Rights Reserved.

#include "HealthComponent.h"

UHealthComponent::UHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	ResetHealth();
}

float UHealthComponent::ApplyHit(const FCombatHitData& HitData)
{
	if (!IsAlive() || HitData.Damage <= 0.0f)
	{
		return 0.0f;
	}

	const bool bSameNonNeutralTeam = Team != ECombatTeam::Neutral && Team == HitData.SourceTeam;
	if (!bAllowFriendlyFire && bSameNonNeutralTeam)
	{
		return 0.0f;
	}

	const float PreviousHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth - HitData.Damage, 0.0f, MaxHealth);
	const float ActualDamage = PreviousHealth - CurrentHealth;
	if (ActualDamage <= 0.0f)
	{
		return 0.0f;
	}

	FCombatHitData AppliedHit = HitData;
	AppliedHit.Damage = ActualDamage;
	OnDamaged.Broadcast(AppliedHit);
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);

	if (CurrentHealth <= 0.0f && !bDead)
	{
		bDead = true;
		OnDeath.Broadcast(AppliedHit);
		OnDeathNative.Broadcast(AppliedHit);
	}

	return ActualDamage;
}

float UHealthComponent::Heal(float Amount, AActor* Healer)
{
	if (!IsAlive() || Amount <= 0.0f)
	{
		return 0.0f;
	}

	const float PreviousHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0.0f, MaxHealth);
	const float ActualHealing = CurrentHealth - PreviousHealth;
	if (ActualHealing > 0.0f)
	{
		OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
	}

	return ActualHealing;
}

void UHealthComponent::ResetHealth()
{
	bDead = false;
	CurrentHealth = FMath::Max(0.0f, MaxHealth);
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}

void UHealthComponent::SetMaxHealth(float NewMaxHealth, bool bRefillHealth)
{
	MaxHealth = FMath::Max(0.0f, NewMaxHealth);
	if (bRefillHealth)
	{
		ResetHealth();
	}
	else
	{
		CurrentHealth = FMath::Clamp(CurrentHealth, 0.0f, MaxHealth);
		bDead = CurrentHealth <= 0.0f;
		OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
	}
}

void UHealthComponent::SetTeam(ECombatTeam NewTeam)
{
	Team = NewTeam;
}

float UHealthComponent::GetHealthPercent() const
{
	return MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f;
}
