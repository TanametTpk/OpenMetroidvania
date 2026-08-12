// Copyright Epic Games, Inc. All Rights Reserved.

#include "SideScrollingBossCube.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CombatDamageFlashComponent.h"
#include "HealthComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ASideScrollingBossCube::ASideScrollingBossCube()
{
	PrimaryActorTick.bCanEverTick = true;
	Tags.AddUnique(FName(TEXT("Boss")));

	DamageBox = CreateDefaultSubobject<UBoxComponent>(TEXT("DamageBox"));
	SetRootComponent(DamageBox);
	DamageBox->SetBoxExtent(FVector(70.0f));
	DamageBox->SetCollisionObjectType(ECC_Pawn);
	DamageBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DamageBox->SetCollisionResponseToAllChannels(ECR_Ignore);

	CubeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CubeMesh"));
	CubeMesh->SetupAttachment(DamageBox);
	CubeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CubeMesh->SetRelativeScale3D(FVector(1.35f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeAsset.Succeeded())
	{
		CubeMesh->SetStaticMesh(CubeAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultCubeMaterial(
		TEXT("/Game/Variant_SideScrolling/Combat/Boss/Materials/M_BossCube.M_BossCube"));
	if (DefaultCubeMaterial.Succeeded())
	{
		CubeMesh->SetMaterial(0, DefaultCubeMaterial.Object);
	}

	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlowLight"));
	GlowLight->SetupAttachment(DamageBox);
	GlowLight->SetLightColor(FLinearColor(0.75f, 0.0f, 0.18f));
	GlowLight->SetIntensity(5000.0f);
	GlowLight->SetAttenuationRadius(650.0f);

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	HealthComponent->SetMaxHealth(20.0f);
	HealthComponent->SetTeam(ECombatTeam::Enemy);

	DamageFlashComponent = CreateDefaultSubobject<UCombatDamageFlashComponent>(TEXT("DamageFlash"));
}

void ASideScrollingBossCube::BeginPlay()
{
	Super::BeginPlay();
	// Blueprint defaults can replace Actor Tags, so enforce the runtime integration tag here too.
	Tags.AddUnique(FName(TEXT("Boss")));
	SetDamageable(false);
}

void ASideScrollingBossCube::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	FlightTime += DeltaSeconds;
	CubeMesh->AddLocalRotation(FRotator(30.0f * DeltaSeconds, 55.0f * DeltaSeconds, 40.0f * DeltaSeconds));

	if (bMoving)
	{
		MoveElapsed += DeltaSeconds;
		const float Alpha = MoveDuration > 0.0f ? FMath::Clamp(MoveElapsed / MoveDuration, 0.0f, 1.0f) : 1.0f;
		SetActorLocation(FMath::Lerp(MoveStart, MoveTarget, FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f)));
		if (Alpha >= 1.0f)
		{
			bMoving = false;
		}
	}
	else if (bFlightMode)
	{
		const FVector Location = GetActorLocation();
		const float Bob = FMath::Sin(FlightTime * 2.2f) * 0.8f;
		SetActorLocation(Location + FVector(0.0f, 0.0f, Bob));
	}
}

void ASideScrollingBossCube::SetDamageable(bool bNewDamageable)
{
	bDamageable = bNewDamageable;
	DamageBox->SetCollisionEnabled(bNewDamageable ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	GlowLight->SetLightColor(bNewDamageable
		? FLinearColor(0.2f, 0.02f, 0.8f)
		: FLinearColor(0.75f, 0.0f, 0.18f));

	const FName CompanionVulnerableTag(TEXT("CompanionVulnerable"));
	if (bNewDamageable)
	{
		Tags.AddUnique(CompanionVulnerableTag);
	}
	else
	{
		Tags.Remove(CompanionVulnerableTag);
	}
}

void ASideScrollingBossCube::MoveToLocation(const FVector& TargetLocation, float Duration)
{
	MoveStart = GetActorLocation();
	MoveTarget = TargetLocation;
	MoveDuration = FMath::Max(0.01f, Duration);
	MoveElapsed = 0.0f;
	bMoving = true;
}

void ASideScrollingBossCube::SetFlightMode(bool bNewFlightMode)
{
	bFlightMode = bNewFlightMode;
}

void ASideScrollingBossCube::SetVisualMaterial(UMaterialInterface* Material)
{
	if (Material)
	{
		CubeMesh->SetMaterial(0, Material);
	}
}
