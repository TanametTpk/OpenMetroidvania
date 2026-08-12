// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "CombatTypes.h"
#include "Components/ActorComponent.h"
#include "MeleeCombatComponent.generated.h"

class ACharacter;
class UAnimMontage;
class UHealthComponent;
class USkeletalMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCombatAttackStateChanged, bool, bIsAttacking);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCombatAttackFinished);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCombatHitDealt, FCombatHitData, HitData);
DECLARE_MULTICAST_DELEGATE(FOnCombatAttackFinishedNative);

UENUM()
enum class EQueuedCombatAttack : uint8
{
	None,
	Combo,
	Charged
};

UCLASS(ClassGroup=(Combat), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class OPENMETROIDVANIA_API UMeleeCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMeleeCombatComponent();

	UPROPERTY(BlueprintAssignable, Category="Combat|Attack")
	FOnCombatAttackStateChanged OnAttackStateChanged;

	UPROPERTY(BlueprintAssignable, Category="Combat|Attack")
	FOnCombatAttackFinished OnAttackFinished;

	FOnCombatAttackFinishedNative OnAttackFinishedNative;

	UPROPERTY(BlueprintAssignable, Category="Combat|Attack")
	FOnCombatHitDealt OnHitDealt;

	UFUNCTION(BlueprintCallable, Category="Combat|Attack")
	void StartComboAttack();

	UFUNCTION(BlueprintCallable, Category="Combat|Attack")
	void StartChargedAttack();

	UFUNCTION(BlueprintCallable, Category="Combat|Attack")
	void ReleaseChargedAttack();

	UFUNCTION(BlueprintCallable, Category="Combat|Attack")
	void CancelAttack();

	UFUNCTION(BlueprintCallable, Category="Combat|Animation")
	void SetComboAttackPlayRate(float NewPlayRate);

	UFUNCTION(BlueprintCallable, Category="Combat|Animation")
	void SetChargedAttackPlayRate(float NewPlayRate);

	UFUNCTION(BlueprintCallable, Category="Combat|Animation")
	void PerformAttackTrace(FName DamageSourceBone);

	UFUNCTION(BlueprintCallable, Category="Combat|Animation")
	void CheckComboWindow();

	UFUNCTION(BlueprintCallable, Category="Combat|Animation")
	void CheckChargeLoop();

	UFUNCTION(BlueprintPure, Category="Combat|Attack")
	bool IsAttacking() const { return bIsAttacking; }

	UFUNCTION(BlueprintPure, Category="Combat|Attack")
	FVector GetAttackDirection() const { return AttackDirection; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Combo")
	TObjectPtr<UAnimMontage> ComboAttackMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Combo")
	TArray<FName> ComboSectionNames;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Charged")
	TObjectPtr<UAnimMontage> ChargedAttackMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Charged")
	FName ChargeLoopSection = TEXT("Charge");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Charged")
	FName ChargeAttackSection = TEXT("Attack");

	/** Playback speed for the light combo montage. Kept per component so enemies can remain readable. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Animation",
		meta=(ClampMin=0.1, ClampMax=3.0, UIMin=0.5, UIMax=2.0))
	float ComboAttackPlayRate = 1.0f;

	/** Playback speed for the charged attack montage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Animation",
		meta=(ClampMin=0.1, ClampMax=3.0, UIMin=0.5, UIMax=2.0))
	float ChargedAttackPlayRate = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Input", meta=(ClampMin=0, Units="s"))
	float AttackInputCacheTimeTolerance = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Input", meta=(ClampMin=0, Units="s"))
	float ComboInputCacheTimeTolerance = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Trace", meta=(ClampMin=0, Units="cm"))
	float MeleeTraceDistance = 75.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Trace", meta=(ClampMin=0, Units="cm"))
	float MeleeTraceRadius = 75.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Damage", meta=(ClampMin=0))
	float MeleeDamage = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Damage", meta=(ClampMin=0, Units="cm/s"))
	float MeleeKnockbackImpulse = 250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Damage", meta=(ClampMin=0, Units="cm/s"))
	float MeleeLaunchImpulse = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Trace")
	bool bHitWorldDynamicObjects = false;

private:
	void BeginComboAttack();
	void BeginChargedAttack();
	bool BeginAttack(UAnimMontage* Montage, EQueuedCombatAttack AttackType);
	void QueueAttack(EQueuedCombatAttack AttackType);
	void HandleMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	void FinishAttack(bool bTryQueuedAttack);
	bool IsQueuedInputFresh(float Tolerance) const;
	UAnimInstance* GetAnimInstance() const;
	ECombatTeam GetOwnerTeam() const;

	UPROPERTY(Transient)
	TObjectPtr<ACharacter> OwnerCharacter;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> OwnerMesh;

	FOnMontageEnded MontageEndedDelegate;
	FVector AttackDirection = FVector::ForwardVector;
	EQueuedCombatAttack CurrentAttackType = EQueuedCombatAttack::None;
	EQueuedCombatAttack QueuedAttackType = EQueuedCombatAttack::None;
	float QueuedInputTime = 0.0f;
	int32 ComboIndex = 0;
	int32 AttackSequence = 0;
	bool bIsAttacking = false;
	bool bChargeHeld = false;
	bool bChargeHasLooped = false;
	bool bChargeReleased = false;
	bool bIgnoringMontageEnd = false;
};
