// Copyright Epic Games, Inc. All Rights Reserved.

#include "SideScrollingBossPlatform.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ASideScrollingBossPlatform::ASideScrollingBossPlatform()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	PlatformMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlatformMesh"));
	PlatformMesh->SetupAttachment(SceneRoot);
	PlatformMesh->SetMobility(EComponentMobility::Movable);
	PlatformMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PlatformMesh->SetCollisionObjectType(ECC_WorldDynamic);
	PlatformMesh->SetCollisionResponseToAllChannels(ECR_Block);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeAsset.Succeeded())
	{
		PlatformMesh->SetStaticMesh(CubeAsset.Object);
	}

	PlatformLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PlatformLight"));
	PlatformLight->SetupAttachment(SceneRoot);
	PlatformLight->SetRelativeLocation(FVector(0.0f, 0.0f, 35.0f));
	PlatformLight->SetLightColor(FLinearColor(0.65f, 0.0f, 0.2f));
	PlatformLight->SetIntensity(2200.0f);
	PlatformLight->SetAttenuationRadius(320.0f);
}

void ASideScrollingBossPlatform::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bMoving)
	{
		return;
	}

	MoveElapsed += DeltaSeconds;
	const float Alpha = FMath::Clamp(MoveElapsed / MoveDuration, 0.0f, 1.0f);
	const float EasedAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f);
	SetActorLocation(FMath::Lerp(MoveStart, MoveTarget, EasedAlpha));

	if (Alpha >= 1.0f)
	{
		bMoving = false;
	}
}

void ASideScrollingBossPlatform::Initialize(const FVector& RetractedLocation, const FVector& Size,
	UMaterialInterface* Material)
{
	RetractedTarget = RetractedLocation;
	SetActorLocation(RetractedTarget);
	PlatformMesh->SetRelativeScale3D(Size / 100.0f);

	if (Material)
	{
		PlatformMesh->SetMaterial(0, Material);
	}
}

void ASideScrollingBossPlatform::MoveToLocation(const FVector& TargetLocation, float Duration)
{
	MoveStart = GetActorLocation();
	MoveTarget = TargetLocation;
	MoveDuration = FMath::Max(0.01f, Duration);
	MoveElapsed = 0.0f;
	bMoving = true;
}

void ASideScrollingBossPlatform::Retract(float Duration)
{
	MoveToLocation(RetractedTarget, Duration);
}
