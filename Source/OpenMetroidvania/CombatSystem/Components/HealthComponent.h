// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatTypes.h"
#include "HealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCombatHealthChanged, float, CurrentHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCombatDamaged, FCombatHitData, HitData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCombatDeath, FCombatHitData, KillingHit);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnCombatDeathNative, const FCombatHitData&);

UCLASS(ClassGroup=(Combat), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class OPENMETROIDVANIA_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHealthComponent();

	UPROPERTY(BlueprintAssignable, Category="Combat|Health")
	FOnCombatHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category="Combat|Health")
	FOnCombatDamaged OnDamaged;

	UPROPERTY(BlueprintAssignable, Category="Combat|Health")
	FOnCombatDeath OnDeath;

	/** Native counterpart for C++ systems and automation listeners. */
	FOnCombatDeathNative OnDeathNative;

	UFUNCTION(BlueprintCallable, Category="Combat|Health")
	float ApplyHit(const FCombatHitData& HitData);

	UFUNCTION(BlueprintCallable, Category="Combat|Health")
	float Heal(float Amount, AActor* Healer);

	UFUNCTION(BlueprintCallable, Category="Combat|Health")
	void ResetHealth();

	UFUNCTION(BlueprintCallable, Category="Combat|Health")
	void SetMaxHealth(float NewMaxHealth, bool bRefillHealth = true);

	UFUNCTION(BlueprintCallable, Category="Combat|Health")
	void SetTeam(ECombatTeam NewTeam);

	UFUNCTION(BlueprintPure, Category="Combat|Health")
	bool IsAlive() const { return !bDead && CurrentHealth > 0.0f; }

	UFUNCTION(BlueprintPure, Category="Combat|Health")
	float GetCurrentHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category="Combat|Health")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category="Combat|Health")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintPure, Category="Combat|Health")
	ECombatTeam GetTeam() const { return Team; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Health", meta=(ClampMin=0))
	float MaxHealth = 5.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Combat|Health")
	float CurrentHealth = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Health")
	ECombatTeam Team = ECombatTeam::Neutral;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Health")
	bool bAllowFriendlyFire = false;

private:
	bool bDead = false;
};
