// Copyright Epic Games, Inc. All Rights Reserved.

#include "SideScrollingBossProjectile.h"

#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "HealthComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ASideScrollingBossProjectile::ASideScrollingBossProjectile()
{
	PrimaryActorTick.bCanEverTick = false;
	InitialLifeSpan = 8.0f;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	SetRootComponent(CollisionSphere);
	CollisionSphere->SetSphereRadius(22.0f);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionSphere->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	CollisionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	CollisionSphere->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	CollisionSphere->SetNotifyRigidBodyCollision(true);

	ProjectileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectileMesh"));
	ProjectileMesh->SetupAttachment(CollisionSphere);
	ProjectileMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ProjectileMesh->SetRelativeScale3D(FVector(0.42f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereAsset.Succeeded())
	{
		ProjectileMesh->SetStaticMesh(SphereAsset.Object);
	}

	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlowLight"));
	GlowLight->SetupAttachment(CollisionSphere);
	GlowLight->SetLightColor(FLinearColor(0.8f, 0.0f, 0.2f));
	GlowLight->SetIntensity(2500.0f);
	GlowLight->SetAttenuationRadius(250.0f);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = CollisionSphere;
	ProjectileMovement->ProjectileGravityScale = 0.0f;
	ProjectileMovement->bRotationFollowsVelocity = true;

	CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &ASideScrollingBossProjectile::HandleOverlap);
	CollisionSphere->OnComponentHit.AddDynamic(this, &ASideScrollingBossProjectile::HandleHit);
}

void ASideScrollingBossProjectile::Initialize(const FVector& Direction, float Speed, float InDamage, AActor* InSource,
	UMaterialInterface* Material)
{
	Damage = InDamage;
	DamageSource = InSource;
	ProjectileMovement->InitialSpeed = Speed;
	ProjectileMovement->MaxSpeed = Speed;
	ProjectileMovement->Velocity = Direction.GetSafeNormal() * Speed;
	if (Material)
	{
		ProjectileMesh->SetMaterial(0, Material);
	}
}

void ASideScrollingBossProjectile::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == DamageSource)
	{
		return;
	}

	if (UHealthComponent* Health = OtherActor->FindComponentByClass<UHealthComponent>())
	{
		if (Health->GetTeam() == ECombatTeam::Player)
		{
			FCombatHitData HitData;
			HitData.SourceActor = DamageSource;
			HitData.SourceTeam = ECombatTeam::Enemy;
			HitData.Damage = Damage;
			HitData.ImpactPoint = GetActorLocation();
			HitData.Impulse = ProjectileMovement->Velocity.GetSafeNormal() * 120.0f;
			Health->ApplyHit(HitData);
			Destroy();
		}
	}
}

void ASideScrollingBossProjectile::HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit)
{
	if (OtherActor != DamageSource)
	{
		Destroy();
	}
}
