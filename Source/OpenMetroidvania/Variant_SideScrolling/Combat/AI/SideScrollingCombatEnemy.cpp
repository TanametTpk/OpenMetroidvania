// Copyright Epic Games, Inc. All Rights Reserved.

#include "SideScrollingCombatEnemy.h"

#include "CombatHealthBarWidget.h"
#include "CombatDamageFlashComponent.h"
#include "HealthComponent.h"
#include "MeleeCombatComponent.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"

ASideScrollingCombatEnemy::ASideScrollingCombatEnemy()
{
	PrimaryActorTick.bCanEverTick = false;

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	HealthComponent->SetMaxHealth(3.0f);
	HealthComponent->SetTeam(ECombatTeam::Enemy);

	MeleeCombatComponent = CreateDefaultSubobject<UMeleeCombatComponent>(TEXT("MeleeCombat"));
	DamageFlashComponent = CreateDefaultSubobject<UCombatDamageFlashComponent>(TEXT("DamageFlash"));

	LifeBarComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("LifeBar"));
	LifeBarComponent->SetupAttachment(RootComponent);
	LifeBarComponent->SetWidgetSpace(EWidgetSpace::Screen);
	LifeBarComponent->SetDrawAtDesiredSize(true);
	LifeBarComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));

	GetCapsuleComponent()->SetCapsuleSize(35.0f, 90.0f);
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->MaxWalkSpeed = 250.0f;
	GetCharacterMovement()->bUseControllerDesiredRotation = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->SetPlaneConstraintNormal(FVector(0.0f, 1.0f, 0.0f));
	GetCharacterMovement()->bConstrainToPlane = true;

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void ASideScrollingCombatEnemy::BeginPlay()
{
	Super::BeginPlay();

	StateTreeAIController = Cast<AAIController>(GetController());
	HealthComponent->OnDamaged.AddDynamic(this, &ASideScrollingCombatEnemy::HandleDamaged);
	HealthComponent->OnDeath.AddDynamic(this, &ASideScrollingCombatEnemy::HandleDeath);
	HealthComponent->OnHealthChanged.AddDynamic(this, &ASideScrollingCombatEnemy::HandleHealthChanged);
	MeleeCombatComponent->OnAttackStateChanged.AddDynamic(this, &ASideScrollingCombatEnemy::HandleAttackStateChanged);
	MeleeCombatComponent->OnAttackFinishedNative.AddUObject(this, &ASideScrollingCombatEnemy::HandleAttackFinished);

	LifeBarWidget = Cast<UCombatHealthBarWidget>(LifeBarComponent->GetUserWidgetObject());
	HandleHealthChanged(HealthComponent->GetCurrentHealth(), HealthComponent->GetMaxHealth());
}

void ASideScrollingCombatEnemy::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(DeathTimer);
	HealthComponent->OnDamaged.RemoveAll(this);
	HealthComponent->OnDeath.RemoveAll(this);
	HealthComponent->OnHealthChanged.RemoveAll(this);
	MeleeCombatComponent->OnAttackStateChanged.RemoveAll(this);
	MeleeCombatComponent->OnAttackFinishedNative.RemoveAll(this);
	OnAttackCompleted.Unbind();

	Super::EndPlay(EndPlayReason);
}

void ASideScrollingCombatEnemy::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	StateTreeAIController = Cast<AAIController>(NewController);
}

void ASideScrollingCombatEnemy::UnPossessed()
{
	StateTreeAIController = nullptr;
	Super::UnPossessed();
}

bool ASideScrollingCombatEnemy::StartMeleeAttack(AActor* Target)
{
	if (bCombatDead || !Target)
	{
		return false;
	}

	FaceTarget(Target);
	MeleeCombatComponent->StartComboAttack();
	return MeleeCombatComponent->IsAttacking();
}

void ASideScrollingCombatEnemy::HandleDamaged(FCombatHitData HitData)
{
	MeleeCombatComponent->CancelAttack();
	if (!HitData.Impulse.IsNearlyZero())
	{
		GetCharacterMovement()->AddImpulse(HitData.Impulse, true);
	}
	BP_OnCombatDamaged(HitData);
}

void ASideScrollingCombatEnemy::HandleDeath(FCombatHitData KillingHit)
{
	if (bCombatDead)
	{
		return;
	}

	bCombatDead = true;
	MeleeCombatComponent->CancelAttack();

	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->StopMovement();
		if (UBrainComponent* Brain = AIController->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Combat enemy died"));
		}
	}

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);
	LifeBarComponent->SetHiddenInGame(true);

	OnEnemyDied.Broadcast();
	OnAttackCompleted.ExecuteIfBound();
	BP_OnCombatDeath(KillingHit);
	GetWorld()->GetTimerManager().SetTimer(DeathTimer, this, &ASideScrollingCombatEnemy::RemoveFromLevel, DeathRemovalTime, false);
}

void ASideScrollingCombatEnemy::HandleHealthChanged(float CurrentHealth, float MaxHealth)
{
	if (LifeBarWidget)
	{
		LifeBarWidget->SetHealthPercent(MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f);
	}
}

void ASideScrollingCombatEnemy::HandleAttackStateChanged(bool bIsAttacking)
{
	if (!bCombatDead)
	{
		GetCharacterMovement()->bOrientRotationToMovement = !bIsAttacking;
	}
}

void ASideScrollingCombatEnemy::HandleAttackFinished()
{
	OnAttackCompleted.ExecuteIfBound();
}

void ASideScrollingCombatEnemy::RemoveFromLevel()
{
	Destroy();
}

void ASideScrollingCombatEnemy::FaceTarget(const AActor* Target)
{
	if (!Target)
	{
		return;
	}

	const float DirectionX = Target->GetActorLocation().X - GetActorLocation().X;
	if (!FMath::IsNearlyZero(DirectionX))
	{
		SetActorRotation(FRotator(0.0f, DirectionX >= 0.0f ? 0.0f : 180.0f, 0.0f));
	}
}
