// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CombatTypes.h"
#include "GameFramework/Character.h"
#include "SideScrollingCombatEnemy.generated.h"

class UCombatHealthBarWidget;
class UCombatDamageFlashComponent;
class UHealthComponent;
class UMeleeCombatComponent;
class UWidgetComponent;
class AAIController;

DECLARE_DELEGATE(FOnSideScrollingEnemyAttackCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSideScrollingCombatEnemyDied);

UCLASS(Abstract)
class OPENMETROIDVANIA_API ASideScrollingCombatEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	ASideScrollingCombatEnemy();

	UPROPERTY(BlueprintAssignable, Category="Combat|Events")
	FOnSideScrollingCombatEnemyDied OnEnemyDied;

	FOnSideScrollingEnemyAttackCompleted OnAttackCompleted;

	UFUNCTION(BlueprintCallable, Category="Combat|AI")
	bool StartMeleeAttack(AActor* Target);

	UFUNCTION(BlueprintPure, Category="Combat")
	UHealthComponent* GetHealthComponent() const { return HealthComponent; }

	UFUNCTION(BlueprintPure, Category="Combat")
	UMeleeCombatComponent* GetMeleeCombatComponent() const { return MeleeCombatComponent; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UMeleeCombatComponent> MeleeCombatComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|Feedback", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UCombatDamageFlashComponent> DamageFlashComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat|UI", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UWidgetComponent> LifeBarComponent;

	UPROPERTY(Transient)
	TObjectPtr<UCombatHealthBarWidget> LifeBarWidget;

	/** Typed controller reference used by StateTree property bindings. */
	UPROPERTY(VisibleInstanceOnly, Transient, Category="AI")
	TObjectPtr<AAIController> StateTreeAIController;

	UPROPERTY(EditAnywhere, Category="Combat|Death", meta=(ClampMin=0, ClampMax=30, Units="s"))
	float DeathRemovalTime = 5.0f;

	UFUNCTION()
	void HandleDamaged(FCombatHitData HitData);

	UFUNCTION()
	void HandleDeath(FCombatHitData KillingHit);

	UFUNCTION()
	void HandleHealthChanged(float CurrentHealth, float MaxHealth);

	UFUNCTION()
	void HandleAttackStateChanged(bool bIsAttacking);

	void HandleAttackFinished();
	void RemoveFromLevel();
	void FaceTarget(const AActor* Target);

	UFUNCTION(BlueprintImplementableEvent, Category="Combat", meta=(DisplayName="On Combat Damaged"))
	void BP_OnCombatDamaged(const FCombatHitData& HitData);

	UFUNCTION(BlueprintImplementableEvent, Category="Combat", meta=(DisplayName="On Combat Death"))
	void BP_OnCombatDeath(const FCombatHitData& KillingHit);

private:
	FTimerHandle DeathTimer;
	bool bCombatDead = false;
};
