// Copyright Epic Games, Inc. All Rights Reserved.

#include "CompanionAssistActor.h"

#include "Animation/AnimationAsset.h"
#include "Animation/AnimInstance.h"
#include "CombatTypes.h"
#include "Components/ArrowComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HealthComponent.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UObjectGlobals.h"

namespace CompanionAssistTags
{
	const FName Immune(TEXT("CompanionImmune"));
	const FName Boss(TEXT("Boss"));
	const FName BossVulnerable(TEXT("CompanionVulnerable"));
}

ACompanionAssistActor::ACompanionAssistActor()
{
	PrimaryActorTick.bCanEverTick = false;
	SetActorEnableCollision(false);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	CubeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cube"));
	CubeMesh->SetupAttachment(SceneRoot);
	CubeMesh->SetRelativeLocation(FVector(100.0f, 0.0f, 30.0f));
	CubeMesh->SetRelativeScale3D(FVector(1.5f));
	CubeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CubeMesh->SetGenerateOverlapEvents(false);

	DemonLordMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("DemonLord"));
	DemonLordMesh->SetupAttachment(SceneRoot);
	DemonLordMesh->SetRelativeLocation(FVector(-100.0f, -100.0f, -80.0f));
	DemonLordMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	DemonLordMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DemonLordMesh->SetGenerateOverlapEvents(false);
	DemonLordMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);

	LaserOrigin = CreateDefaultSubobject<UArrowComponent>(TEXT("LaserOrigin"));
	LaserOrigin->SetupAttachment(SceneRoot);
	LaserOrigin->SetRelativeLocation(FVector(175.0f, 0.0f, 30.0f));
	LaserOrigin->SetArrowColor(FColor(220, 20, 90));
	LaserOrigin->SetArrowSize(1.25f);
	LaserOrigin->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAssetFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeAssetFinder.Succeeded())
	{
		CubeMeshAsset = CubeAssetFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> DemonLordFinder(
		TEXT("/Game/OpenMetroidvania/unreal_anime_rig.unreal_anime_rig"));
	if (DemonLordFinder.Succeeded())
	{
		DemonLordSkeletalMesh = DemonLordFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UAnimationAsset> AnimationFinder(
		TEXT("/Game/OpenMetroidvania/Companion/AS_DemonLord_AssistCastLoop.AS_DemonLord_AssistCastLoop"));
	if (AnimationFinder.Succeeded())
	{
		AssistAnimation = AnimationFinder.Object;
	}

	VisualLaserClass = ASideScrollingBossLaser::StaticClass();
	VisualLaserSpec.Length = 1800.0f;
	VisualLaserSpec.Thickness = 220.0f;
	VisualLaserSpec.TelegraphDuration = ChargeDuration;
	VisualLaserSpec.ActiveDuration = BeamDuration;
	VisualLaserSpec.Damage = 0.0f;
	VisualLaserSpec.bApplyGameplayDamage = false;
}

void ACompanionAssistActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyVisualConfiguration();
}

void ACompanionAssistActor::BeginPlay()
{
	Super::BeginPlay();
	// The open-source setup script can create this optional animation after the
	// native CDO has already been constructed. Resolve it lazily so the first
	// editor session works without forcing another restart; designer overrides
	// still win because we only fill an empty slot.
	if (!AssistAnimation)
	{
		AssistAnimation = LoadObject<UAnimationAsset>(
			nullptr,
			TEXT("/Game/OpenMetroidvania/Companion/AS_DemonLord_AssistCastLoop.AS_DemonLord_AssistCastLoop"));
	}
	ApplyVisualConfiguration();
}

void ACompanionAssistActor::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(FireTimer);
	GetWorldTimerManager().ClearTimer(ExitTimer);
	GetWorldTimerManager().ClearTimer(FinishTimer);
	BroadcastFinishedOnce();

	Super::EndPlay(EndPlayReason);
}

bool ACompanionAssistActor::ActivateAssist(AActor* InDamageSource, const TArray<AActor*>& InTargets)
{
	if (bActivated || bFinished || !InDamageSource)
	{
		return false;
	}

	PendingTargets.Reset();
	for (AActor* Target : InTargets)
	{
		if (!CanDamageTarget(Target))
		{
			continue;
		}

		const bool bAlreadyAdded = PendingTargets.ContainsByPredicate(
			[Target](const TWeakObjectPtr<AActor>& ExistingTarget)
			{
				return ExistingTarget.Get() == Target;
			});
		if (!bAlreadyAdded)
		{
			PendingTargets.Add(Target);
		}
	}

	if (PendingTargets.IsEmpty())
	{
		return false;
	}

	DamageSource = InDamageSource;
	bActivated = true;

	ApplyVisualConfiguration();
	if (AssistAnimation)
	{
		DemonLordMesh->PlayAnimation(AssistAnimation, true);
	}

	SpawnVisualLaser();
	BP_OnAssistChargeStarted();

	const float SafeChargeDuration = FMath::Max(0.01f, ChargeDuration);
	const float SafeBeamDuration = FMath::Max(0.01f, BeamDuration);
	const float SafeExitDuration = FMath::Max(0.0f, ExitDuration);

	GetWorldTimerManager().SetTimer(FireTimer, this, &ACompanionAssistActor::FireAssist,
		SafeChargeDuration, false);
	GetWorldTimerManager().SetTimer(ExitTimer, this, &ACompanionAssistActor::BeginExit,
		SafeChargeDuration + SafeBeamDuration, false);
	GetWorldTimerManager().SetTimer(FinishTimer, this, &ACompanionAssistActor::FinishAssist,
		SafeChargeDuration + SafeBeamDuration + SafeExitDuration, false);
	SetLifeSpan(SafeChargeDuration + SafeBeamDuration + SafeExitDuration + 1.0f);

	return true;
}

void ACompanionAssistActor::ApplyVisualConfiguration()
{
	if (CubeMeshAsset)
	{
		CubeMesh->SetStaticMesh(CubeMeshAsset);
	}
	if (DemonLordSkeletalMesh)
	{
		DemonLordMesh->SetSkeletalMeshAsset(DemonLordSkeletalMesh);
	}
	if (AssistAnimation)
	{
		DemonLordMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		DemonLordMesh->SetAnimation(AssistAnimation);
	}
}

bool ACompanionAssistActor::CanDamageTarget(const AActor* Target) const
{
	if (!IsValid(Target) || Target == DamageSource.Get() || Target->ActorHasTag(CompanionAssistTags::Immune))
	{
		return false;
	}

	const UHealthComponent* Health = Target->FindComponentByClass<UHealthComponent>();
	if (!Health || !Health->IsAlive() || Health->GetTeam() != ECombatTeam::Enemy)
	{
		return false;
	}

	return !Target->ActorHasTag(CompanionAssistTags::Boss)
		|| Target->ActorHasTag(CompanionAssistTags::BossVulnerable);
}

bool ACompanionAssistActor::DamageTarget(AActor* Target) const
{
	if (!CanDamageTarget(Target))
	{
		return false;
	}

	UHealthComponent* Health = Target->FindComponentByClass<UHealthComponent>();
	if (!Health)
	{
		return false;
	}

	FCombatHitData HitData;
	HitData.SourceActor = DamageSource.IsValid() ? DamageSource.Get() : const_cast<ACompanionAssistActor*>(this);
	HitData.SourceTeam = ECombatTeam::Player;
	HitData.Damage = Target->ActorHasTag(CompanionAssistTags::Boss)
		? FMath::Max(0.0f, BossDamage)
		: Health->GetCurrentHealth() + 1.0f;
	HitData.ImpactPoint = Target->GetActorLocation();

	return Health->ApplyHit(HitData) > 0.0f;
}

void ACompanionAssistActor::SpawnVisualLaser()
{
	UWorld* World = GetWorld();
	if (!World || !VisualLaserClass || !LaserOrigin)
	{
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.Instigator = Cast<APawn>(DamageSource.Get());
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ASideScrollingBossLaser* Laser = World->SpawnActor<ASideScrollingBossLaser>(
		VisualLaserClass, LaserOrigin->GetComponentTransform(), SpawnParameters);
	if (!Laser)
	{
		return;
	}

	FSideScrollingBossLaserSpec RuntimeSpec = VisualLaserSpec;
	RuntimeSpec.TelegraphDuration = FMath::Max(0.01f, ChargeDuration);
	RuntimeSpec.ActiveDuration = FMath::Max(0.01f, BeamDuration);
	RuntimeSpec.Damage = 0.0f;
	RuntimeSpec.bApplyGameplayDamage = false;
	Laser->Initialize(RuntimeSpec, DamageSource.Get(), TelegraphMaterial, BeamMaterial);
	SpawnedLaser = Laser;
}

void ACompanionAssistActor::FireAssist()
{
	if (bFinished)
	{
		return;
	}

	int32 DamagedTargetCount = 0;
	for (const TWeakObjectPtr<AActor>& Target : PendingTargets)
	{
		DamagedTargetCount += DamageTarget(Target.Get()) ? 1 : 0;
	}
	PendingTargets.Reset();

	BP_OnAssistBeamFired(DamagedTargetCount);
}

void ACompanionAssistActor::BeginExit()
{
	if (!bFinished)
	{
		BP_OnAssistExitStarted();
	}
}

void ACompanionAssistActor::FinishAssist()
{
	if (bFinished)
	{
		return;
	}

	bFinished = true;
	SetLifeSpan(0.0f);
	BroadcastFinishedOnce();
	Destroy();
}

void ACompanionAssistActor::BroadcastFinishedOnce()
{
	if (!bActivated)
	{
		return;
	}

	// Clearing the activated flag makes the broadcast idempotent across FinishAssist and EndPlay.
	bActivated = false;
	OnAssistFinished.Broadcast(this);
}
