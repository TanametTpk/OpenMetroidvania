// Copyright Epic Games, Inc. All Rights Reserved.

#include "SideScrollingBossLaser.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "HealthComponent.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ASideScrollingBossLaser::ASideScrollingBossLaser()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	TelegraphMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Telegraph"));
	TelegraphMesh->SetupAttachment(SceneRoot);
	TelegraphMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Beam"));
	BeamMesh->SetupAttachment(SceneRoot);
	BeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeamMesh->SetHiddenInGame(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeAsset.Succeeded())
	{
		TelegraphMesh->SetStaticMesh(CubeAsset.Object);
		BeamMesh->SetStaticMesh(CubeAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultTelegraphMaterial(
		TEXT("/Game/Variant_SideScrolling/Combat/Boss/Materials/M_BossTelegraph.M_BossTelegraph"));
	if (DefaultTelegraphMaterial.Succeeded())
	{
		TelegraphMesh->SetMaterial(0, DefaultTelegraphMaterial.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultBeamMaterial(
		TEXT("/Game/Variant_SideScrolling/Combat/Boss/Materials/M_BossHazard.M_BossHazard"));
	if (DefaultBeamMaterial.Succeeded())
	{
		BeamMesh->SetMaterial(0, DefaultBeamMaterial.Object);
	}

	DamageBox = CreateDefaultSubobject<UBoxComponent>(TEXT("DamageBox"));
	DamageBox->SetupAttachment(SceneRoot);
	DamageBox->SetCollisionObjectType(ECC_WorldDynamic);
	DamageBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DamageBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	DamageBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	DamageBox->OnComponentBeginOverlap.AddDynamic(this, &ASideScrollingBossLaser::HandleOverlap);

	BeamLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeamLight"));
	BeamLight->SetupAttachment(SceneRoot);
	BeamLight->SetLightColor(FLinearColor(0.8f, 0.0f, 0.18f));
	BeamLight->SetIntensity(0.0f);
	BeamLight->SetAttenuationRadius(900.0f);
}

void ASideScrollingBossLaser::Initialize(float Length, float Thickness, float TelegraphDuration, float ActiveDuration,
	float InDamage, AActor* InSource, UMaterialInterface* TelegraphMaterial, UMaterialInterface* BeamMaterial)
{
	FSideScrollingBossLaserSpec Spec;
	Spec.Length = Length;
	Spec.Thickness = Thickness;
	Spec.TelegraphDuration = TelegraphDuration;
	Spec.ActiveDuration = ActiveDuration;
	Spec.Damage = InDamage;
	Initialize(Spec, InSource, TelegraphMaterial, BeamMaterial);
}

void ASideScrollingBossLaser::Initialize(const FSideScrollingBossLaserSpec& Spec, AActor* InSource,
	UMaterialInterface* TelegraphMaterial, UMaterialInterface* BeamMaterial)
{
	const float Length = FMath::Max(1.0f, Spec.Length);
	const float Thickness = FMath::Max(1.0f, Spec.Thickness);
	Damage = Spec.Damage;
	bApplyGameplayDamage = Spec.bApplyGameplayDamage;
	DamageSource = InSource;
	BeamDuration = FMath::Max(0.01f, Spec.ActiveDuration);

	const FVector CenterOffset(Length * 0.5f, 0.0f, 0.0f);
	TelegraphMesh->SetRelativeLocation(CenterOffset);
	TelegraphMesh->SetRelativeScale3D(FVector(Length / 100.0f, 0.06f, FMath::Max(0.04f, Thickness * 0.18f / 100.0f)));
	BeamMesh->SetRelativeLocation(CenterOffset);
	BeamMesh->SetRelativeScale3D(FVector(Length / 100.0f, 0.35f, Thickness / 100.0f));
	DamageBox->SetRelativeLocation(CenterOffset);
	DamageBox->SetBoxExtent(FVector(Length * 0.5f, 120.0f, Thickness * 0.5f));

	if (TelegraphMaterial)
	{
		TelegraphMesh->SetMaterial(0, TelegraphMaterial);
	}
	if (BeamMaterial)
	{
		BeamMesh->SetMaterial(0, BeamMaterial);
	}

	if (Spec.Orientation == ESideScrollingBossLaserOrientation::Vertical)
	{
		SetActorRotation(FRotator(-90.0f, 0.0f, 0.0f));
	}

	GetWorldTimerManager().SetTimer(TelegraphTimer, this, &ASideScrollingBossLaser::ActivateBeam,
		FMath::Max(0.01f, Spec.TelegraphDuration), false);
}

void ASideScrollingBossLaser::SetRotationSweep(float StartPitch, float EndPitch)
{
	bSweeping = true;
	SetActorTickEnabled(true);
	SweepStartPitch = StartPitch;
	SweepEndPitch = EndPitch;
	SetActorRotation(FRotator(StartPitch, 0.0f, 0.0f));
}

void ASideScrollingBossLaser::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bActive && bSweeping)
	{
		ActiveElapsed += DeltaSeconds;
		const float Alpha = FMath::Clamp(ActiveElapsed / BeamDuration, 0.0f, 1.0f);
		const float EasedAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f);
		SetActorRotation(FRotator(FMath::Lerp(SweepStartPitch, SweepEndPitch, EasedAlpha), 0.0f, 0.0f));

		if (bApplyGameplayDamage)
		{
			TArray<AActor*> OverlappingActors;
			DamageBox->GetOverlappingActors(OverlappingActors);
			for (AActor* Actor : OverlappingActors)
			{
				TryDamageActor(Actor);
			}
		}
	}
}

void ASideScrollingBossLaser::ActivateBeam()
{
	bActive = true;
	ActiveElapsed = 0.0f;
	TelegraphMesh->SetHiddenInGame(true);
	BeamMesh->SetHiddenInGame(false);
	BeamLight->SetIntensity(12000.0f);
	DamageBox->SetCollisionEnabled(bApplyGameplayDamage ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);

	if (bApplyGameplayDamage)
	{
		TArray<AActor*> OverlappingActors;
		DamageBox->GetOverlappingActors(OverlappingActors);
		for (AActor* Actor : OverlappingActors)
		{
			TryDamageActor(Actor);
		}
	}

	GetWorldTimerManager().SetTimer(ActiveTimer, this, &ASideScrollingBossLaser::FinishBeam, BeamDuration, false);
}

void ASideScrollingBossLaser::FinishBeam()
{
	bActive = false;
	SetActorTickEnabled(false);
	DamageBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Destroy();
}

void ASideScrollingBossLaser::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryDamageActor(OtherActor);
}

void ASideScrollingBossLaser::TryDamageActor(AActor* OtherActor)
{
	if (!bApplyGameplayDamage || !bActive || !OtherActor || DamagedActors.Contains(OtherActor))
	{
		return;
	}

	if (UHealthComponent* Health = OtherActor->FindComponentByClass<UHealthComponent>())
	{
		if (Health->GetTeam() == ECombatTeam::Player)
		{
			DamagedActors.Add(OtherActor);
			FCombatHitData HitData;
			HitData.SourceActor = DamageSource;
			HitData.SourceTeam = ECombatTeam::Enemy;
			HitData.Damage = Damage >= 1000.0f ? Health->GetCurrentHealth() + 1000.0f : Damage;
			HitData.ImpactPoint = OtherActor->GetActorLocation();
			Health->ApplyHit(HitData);
		}
	}
}
