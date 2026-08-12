// Copyright Epic Games, Inc. All Rights Reserved.

#include "SideScrollingBossPresentation.h"

#include "Camera/CameraComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ASideScrollingBossPresentation::ASideScrollingBossPresentation()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	ChairMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Chair"));
	ChairMesh->SetupAttachment(SceneRoot);
	ChairMesh->SetRelativeLocation(FVector(1400.0f, -220.0f, 420.0f));
	ChairMesh->SetRelativeScale3D(FVector(4.0f, 3.4f, 7.8f));
	ChairMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeAsset.Succeeded())
	{
		ChairMesh->SetStaticMesh(CubeAsset.Object);
	}

	DemonLordMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("DemonLord"));
	DemonLordMesh->SetupAttachment(SceneRoot);
	DemonLordMesh->SetRelativeLocation(FVector(1405.0f, -80.0f, 190.0f));
	DemonLordMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	DemonLordMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ArtifactSpawnPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("ArtifactSpawnPoint"));
	ArtifactSpawnPoint->SetupAttachment(SceneRoot);
	ArtifactSpawnPoint->SetRelativeLocation(FVector(1400.0f, -60.0f, 950.0f));
	ArtifactSpawnPoint->SetArrowColor(FColor(190, 20, 70));
	ArtifactSpawnPoint->SetArrowSize(1.5f);

	ThroneCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ThroneCamera"));
	ThroneCamera->SetupAttachment(SceneRoot);
	ThroneCamera->SetRelativeLocation(FVector(1450.0f, 950.0f, 850.0f));
	ThroneCamera->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	ThroneCamera->SetFieldOfView(55.0f);
	ThroneCamera->SetActive(false);

	ChargeLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ChargeLight"));
	ChargeLight->SetupAttachment(SceneRoot);
	ChargeLight->SetRelativeLocation(FVector(1450.0f, -100.0f, 700.0f));
	ChargeLight->SetLightColor(FLinearColor(0.75f, 0.0f, 0.12f));
	ChargeLight->SetIntensity(IdleChargeIntensity);
	ChargeLight->SetAttenuationRadius(1100.0f);
}

void ASideScrollingBossPresentation::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (ChairMaterial)
	{
		ChairMesh->SetMaterial(0, ChairMaterial);
	}
	ChargeLight->SetIntensity(IdleChargeIntensity);
}

FTransform ASideScrollingBossPresentation::GetArtifactSpawnTransform() const
{
	return ArtifactSpawnPoint ? ArtifactSpawnPoint->GetComponentTransform() : GetActorTransform();
}

void ASideScrollingBossPresentation::SetThroneCameraActive(bool bActive)
{
	if (ThroneCamera)
	{
		ThroneCamera->SetActive(bActive);
	}
}

void ASideScrollingBossPresentation::SetFinaleChargeActive(bool bActive)
{
	if (ChargeLight)
	{
		ChargeLight->SetIntensity(bActive ? FinaleChargeIntensity : IdleChargeIntensity);
	}
}

void ASideScrollingBossPresentation::NotifyEncounterStarted()
{
	BP_OnEncounterStarted();
}

void ASideScrollingBossPresentation::NotifyBossExhausted()
{
	BP_OnBossExhausted();
}

void ASideScrollingBossPresentation::NotifyFinaleStarted()
{
	BP_OnFinaleStarted();
}

void ASideScrollingBossPresentation::NotifyDefeat()
{
	BP_OnDefeat();
}
