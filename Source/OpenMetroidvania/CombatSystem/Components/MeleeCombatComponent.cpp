// Copyright Epic Games, Inc. All Rights Reserved.

#include "MeleeCombatComponent.h"

#include "CombatTypes.h"
#include "HealthComponent.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

namespace
{
	TArray<FHitResult> GetUniqueActorHits(const TArray<FHitResult>& Hits)
	{
		TSet<AActor*> ProcessedActors;
		TArray<FHitResult> UniqueHits;
		UniqueHits.Reserve(Hits.Num());

		for (const FHitResult& Hit : Hits)
		{
			AActor* HitActor = Hit.GetActor();
			if (HitActor && !ProcessedActors.Contains(HitActor))
			{
				ProcessedActors.Add(HitActor);
				UniqueHits.Add(Hit);
			}
		}

		return UniqueHits;
	}
}

UMeleeCombatComponent::UMeleeCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	ComboSectionNames = {TEXT("Melee01"), TEXT("Melee02"), TEXT("Melee03")};
	MontageEndedDelegate.BindUObject(this, &UMeleeCombatComponent::HandleMontageEnded);
}

void UMeleeCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<ACharacter>(GetOwner());
	OwnerMesh = OwnerCharacter ? OwnerCharacter->GetMesh() : nullptr;
}

void UMeleeCombatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelAttack();
	Super::EndPlay(EndPlayReason);
}

void UMeleeCombatComponent::StartComboAttack()
{
	if (bIsAttacking)
	{
		QueueAttack(EQueuedCombatAttack::Combo);
		return;
	}

	BeginComboAttack();
}

void UMeleeCombatComponent::StartChargedAttack()
{
	bChargeHeld = true;
	if (bIsAttacking)
	{
		QueueAttack(EQueuedCombatAttack::Charged);
		return;
	}

	BeginChargedAttack();
}

void UMeleeCombatComponent::ReleaseChargedAttack()
{
	bChargeHeld = false;
	if (bIsAttacking && CurrentAttackType == EQueuedCombatAttack::Charged && bChargeHasLooped && !bChargeReleased)
	{
		bChargeReleased = true;
		if (UAnimInstance* AnimInstance = GetAnimInstance())
		{
			AnimInstance->Montage_JumpToSection(ChargeAttackSection, ChargedAttackMontage);
		}
	}
}

void UMeleeCombatComponent::CancelAttack()
{
	QueuedAttackType = EQueuedCombatAttack::None;
	bChargeHeld = false;

	if (!bIsAttacking)
	{
		return;
	}

	bIgnoringMontageEnd = true;
	if (UAnimInstance* AnimInstance = GetAnimInstance())
	{
		if (UAnimMontage* ActiveMontage = CurrentAttackType == EQueuedCombatAttack::Combo
			? ComboAttackMontage.Get()
			: ChargedAttackMontage.Get())
		{
			AnimInstance->Montage_Stop(0.1f, ActiveMontage);
		}
	}
	bIgnoringMontageEnd = false;
	FinishAttack(false);
}

void UMeleeCombatComponent::SetComboAttackPlayRate(float NewPlayRate)
{
	ComboAttackPlayRate = FMath::Max(0.1f, NewPlayRate);
}

void UMeleeCombatComponent::SetChargedAttackPlayRate(float NewPlayRate)
{
	ChargedAttackPlayRate = FMath::Max(0.1f, NewPlayRate);
}

void UMeleeCombatComponent::PerformAttackTrace(FName DamageSourceBone)
{
	if (!bIsAttacking || !OwnerCharacter || !OwnerMesh || !GetWorld())
	{
		return;
	}

	const FVector TraceStart = OwnerMesh->DoesSocketExist(DamageSourceBone)
		? OwnerMesh->GetSocketLocation(DamageSourceBone)
		: OwnerCharacter->GetActorLocation();
	const FVector TraceEnd = TraceStart + AttackDirection * MeleeTraceDistance;

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	if (bHitWorldDynamicObjects)
	{
		ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SideScrollerCombatTrace), false, OwnerCharacter);
	FCollisionShape CollisionShape;
	CollisionShape.SetSphere(MeleeTraceRadius);

	TArray<FHitResult> Hits;
	if (!GetWorld()->SweepMultiByObjectType(Hits, TraceStart, TraceEnd, FQuat::Identity, ObjectParams, CollisionShape, QueryParams))
	{
		return;
	}

	for (const FHitResult& Hit : GetUniqueActorHits(Hits))
	{
		AActor* HitActor = Hit.GetActor();
		UHealthComponent* TargetHealth = HitActor->FindComponentByClass<UHealthComponent>();
		if (!TargetHealth)
		{
			continue;
		}

		FCombatHitData HitData;
		HitData.SourceActor = OwnerCharacter;
		HitData.SourceTeam = GetOwnerTeam();
		HitData.Damage = MeleeDamage;
		HitData.ImpactPoint = Hit.ImpactPoint;
		HitData.Impulse = AttackDirection * MeleeKnockbackImpulse + FVector::UpVector * MeleeLaunchImpulse;
		HitData.AttackId = AttackSequence;

		const float AppliedDamage = TargetHealth->ApplyHit(HitData);
		if (AppliedDamage > 0.0f)
		{
			HitData.Damage = AppliedDamage;
			OnHitDealt.Broadcast(HitData);
		}
	}
}

void UMeleeCombatComponent::CheckComboWindow()
{
	if (!bIsAttacking || CurrentAttackType != EQueuedCombatAttack::Combo)
	{
		return;
	}

	if (QueuedAttackType != EQueuedCombatAttack::Combo || !IsQueuedInputFresh(ComboInputCacheTimeTolerance))
	{
		return;
	}

	QueuedAttackType = EQueuedCombatAttack::None;
	++ComboIndex;
	if (ComboSectionNames.IsValidIndex(ComboIndex))
	{
		if (UAnimInstance* AnimInstance = GetAnimInstance())
		{
			AnimInstance->Montage_JumpToSection(ComboSectionNames[ComboIndex], ComboAttackMontage);
		}
	}
}

void UMeleeCombatComponent::CheckChargeLoop()
{
	if (!bIsAttacking || CurrentAttackType != EQueuedCombatAttack::Charged)
	{
		return;
	}

	bChargeHasLooped = true;
	bChargeReleased = !bChargeHeld;
	if (UAnimInstance* AnimInstance = GetAnimInstance())
	{
		AnimInstance->Montage_JumpToSection(bChargeReleased ? ChargeAttackSection : ChargeLoopSection, ChargedAttackMontage);
	}
}

void UMeleeCombatComponent::BeginComboAttack()
{
	ComboIndex = 0;
	BeginAttack(ComboAttackMontage, EQueuedCombatAttack::Combo);
}

void UMeleeCombatComponent::BeginChargedAttack()
{
	bChargeHasLooped = false;
	bChargeReleased = false;
	BeginAttack(ChargedAttackMontage, EQueuedCombatAttack::Charged);
}

bool UMeleeCombatComponent::BeginAttack(UAnimMontage* Montage, EQueuedCombatAttack AttackType)
{
	if (!OwnerCharacter || !OwnerMesh || !Montage)
	{
		return false;
	}

	if (const UHealthComponent* Health = OwnerCharacter->FindComponentByClass<UHealthComponent>())
	{
		if (!Health->IsAlive())
		{
			return false;
		}
	}

	UAnimInstance* AnimInstance = GetAnimInstance();
	const float PlayRate = AttackType == EQueuedCombatAttack::Charged
		? ChargedAttackPlayRate
		: ComboAttackPlayRate;
	if (!AnimInstance || AnimInstance->Montage_Play(Montage, PlayRate) <= 0.0f)
	{
		return false;
	}

	AttackDirection = OwnerCharacter->GetActorForwardVector();
	AttackDirection.Y = 0.0f;
	AttackDirection.Z = 0.0f;
	AttackDirection = AttackDirection.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);

	CurrentAttackType = AttackType;
	bIsAttacking = true;
	++AttackSequence;
	AnimInstance->Montage_SetEndDelegate(MontageEndedDelegate, Montage);
	OnAttackStateChanged.Broadcast(true);
	return true;
}

void UMeleeCombatComponent::QueueAttack(EQueuedCombatAttack AttackType)
{
	QueuedAttackType = AttackType;
	QueuedInputTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
}

void UMeleeCombatComponent::HandleMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (!bIgnoringMontageEnd)
	{
		FinishAttack(true);
	}
}

void UMeleeCombatComponent::FinishAttack(bool bTryQueuedAttack)
{
	if (!bIsAttacking)
	{
		return;
	}

	bIsAttacking = false;
	CurrentAttackType = EQueuedCombatAttack::None;
	OnAttackStateChanged.Broadcast(false);
	OnAttackFinished.Broadcast();
	OnAttackFinishedNative.Broadcast();

	const EQueuedCombatAttack NextAttack = QueuedAttackType;
	const bool bHasFreshQueuedAttack = bTryQueuedAttack && NextAttack != EQueuedCombatAttack::None
		&& IsQueuedInputFresh(AttackInputCacheTimeTolerance);
	QueuedAttackType = EQueuedCombatAttack::None;

	if (bHasFreshQueuedAttack)
	{
		if (NextAttack == EQueuedCombatAttack::Charged && bChargeHeld)
		{
			BeginChargedAttack();
		}
		else if (NextAttack == EQueuedCombatAttack::Combo)
		{
			BeginComboAttack();
		}
	}
}

bool UMeleeCombatComponent::IsQueuedInputFresh(float Tolerance) const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() - QueuedInputTime <= Tolerance;
}

UAnimInstance* UMeleeCombatComponent::GetAnimInstance() const
{
	return OwnerMesh ? OwnerMesh->GetAnimInstance() : nullptr;
}

ECombatTeam UMeleeCombatComponent::GetOwnerTeam() const
{
	if (const UHealthComponent* Health = OwnerCharacter
		? OwnerCharacter->FindComponentByClass<UHealthComponent>()
		: nullptr)
	{
		return Health->GetTeam();
	}

	return ECombatTeam::Neutral;
}

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatMeleeTraceDeduplicationTest,
	"OpenMetroidvania.Combat.Melee.TraceDeduplication",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatMeleeTraceDeduplicationTest::RunTest(const FString& Parameters)
{
	AActor* FirstActor = NewObject<AActor>();
	AActor* SecondActor = NewObject<AActor>();

	const FHitResult FirstHit(FirstActor, nullptr, FVector(1.0f, 0.0f, 0.0f), FVector::UpVector);
	const FHitResult DuplicateFirstHit(FirstActor, nullptr, FVector(2.0f, 0.0f, 0.0f), FVector::UpVector);
	const FHitResult SecondHit(SecondActor, nullptr, FVector(3.0f, 0.0f, 0.0f), FVector::UpVector);

	const TArray<FHitResult> UniqueHits = GetUniqueActorHits(
		{FirstHit, DuplicateFirstHit, SecondHit, FHitResult()});
	TestEqual(TEXT("Multiple components on one actor resolve to one trace hit"), UniqueHits.Num(), 2);
	TestTrue(TEXT("The first hit for an actor is retained"), UniqueHits[0].GetActor() == FirstActor);
	TestTrue(TEXT("Other actors remain damageable in the same trace"), UniqueHits[1].GetActor() == SecondActor);
	return true;
}

#endif
