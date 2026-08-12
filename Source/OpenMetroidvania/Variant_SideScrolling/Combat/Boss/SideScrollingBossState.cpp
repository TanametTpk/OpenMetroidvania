// Copyright Epic Games, Inc. All Rights Reserved.

#include "SideScrollingBossState.h"

#include "HealthComponent.h"
#include "SideScrollingBossCube.h"
#include "SideScrollingBossEncounter.h"
#include "SideScrollingBossLaser.h"
#include "TimerManager.h"

void USideScrollingBossState::Initialize(ASideScrollingBossEncounter* InContext)
{
	Context = InContext;
}

void USideScrollingBossState::Exit()
{
	if (Context)
	{
		for (FTimerHandle& Timer : StateTimers)
		{
			Context->GetWorldTimerManager().ClearTimer(Timer);
		}
	}
	StateTimers.Empty();
	Context = nullptr;
}

void USideScrollingBossState::Schedule(float Delay, TFunction<void()> Action)
{
	if (!Context)
	{
		return;
	}

	FTimerHandle Timer;
	FTimerDelegate Delegate = FTimerDelegate::CreateWeakLambda(this,
		[Action = MoveTemp(Action)]() mutable
		{
			Action();
		});
	Context->GetWorldTimerManager().SetTimer(Timer, Delegate, FMath::Max(0.01f, Delay), false);
	StateTimers.Add(Timer);
}

void USideScrollingBossIntroState::Enter()
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	if (!Encounter)
	{
		return;
	}

	Encounter->SetStatePresentation(ESideScrollingBossEncounterState::Intro, ESideScrollingBossPattern::None);
	Schedule(1.5f, [Encounter]()
	{
		Encounter->TransitionTo(USideScrollingBossFanVolleyState::StaticClass());
	});
}

void USideScrollingBossFanVolleyState::Enter()
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	if (!Encounter)
	{
		return;
	}

	Encounter->BeginAttackCycle();
	Encounter->SetStatePresentation(
		ESideScrollingBossEncounterState::Attacking, ESideScrollingBossPattern::FanVolley);
	VolleyIndex = 0;
	Schedule(0.9f, [this]() { FireVolley(); });
}

void USideScrollingBossFanVolleyState::FireVolley()
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	ASideScrollingBossCube* Boss = Encounter ? Encounter->GetBossCube() : nullptr;
	APawn* Player = Encounter ? Encounter->GetPlayerPawn() : nullptr;
	if (!Boss || !Player)
	{
		return;
	}

	const int32 Cycle = Encounter->GetEffectiveCycleIndex();
	const int32 BulletCount = Cycle > 1 ? 6 : 5;
	const FVector Aim = (Player->GetActorLocation() - Boss->GetActorLocation()).GetSafeNormal();
	constexpr float Spread = 48.0f;

	for (int32 Index = 0; Index < BulletCount; ++Index)
	{
		const float Alpha = BulletCount > 1
			? static_cast<float>(Index) / static_cast<float>(BulletCount - 1)
			: 0.5f;
		const FVector Direction = Aim.RotateAngleAxis(
			FMath::Lerp(-Spread * 0.5f, Spread * 0.5f, Alpha), FVector::YAxisVector);
		Encounter->SpawnBossProjectile(
			Boss->GetActorLocation(), Direction, 560.0f + FMath::Min(Cycle - 1, 3) * 35.0f);
	}

	++VolleyIndex;
	if (VolleyIndex < 3)
	{
		const float Interval = FMath::Max(0.5f, 0.72f - (Cycle - 1) * 0.05f);
		Schedule(Interval, [this]() { FireVolley(); });
	}
	else
	{
		Schedule(1.0f, [Encounter]()
		{
			Encounter->TransitionTo(USideScrollingBossLaneLaserState::StaticClass());
		});
	}
}

void USideScrollingBossLaneLaserState::Enter()
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	if (!Encounter)
	{
		return;
	}

	Encounter->SetStatePresentation(
		ESideScrollingBossEncounterState::Attacking, ESideScrollingBossPattern::VerticalLanes);
	WaveIndex = 0;
	WaveCount = Encounter->GetEffectiveCycleIndex() > 1 ? 4 : 3;
	WarnWave();
}

void USideScrollingBossLaneLaserState::WarnWave()
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	if (!Encounter)
	{
		return;
	}

	const int32 SafeStart = (WaveIndex * 2 + Encounter->GetEffectiveCycleIndex()) % 6;
	for (int32 Lane = 0; Lane < 7; ++Lane)
	{
		if (Lane == SafeStart || Lane == SafeStart + 1)
		{
			continue;
		}

		const float X = Encounter->GetArenaCenter().X
			+ FMath::Lerp(-Encounter->GetArenaHalfWidth() + 180.0f,
				Encounter->GetArenaHalfWidth() - 180.0f, Lane / 6.0f);

		FSideScrollingBossLaserSpec Spec;
		Spec.Orientation = ESideScrollingBossLaserOrientation::Vertical;
		Spec.Length = 1750.0f;
		Spec.Thickness = 42.0f;
		Spec.TelegraphDuration = 0.5f;
		Spec.ActiveDuration = 0.24f;
		Spec.Damage = 1.0f;
		Encounter->SpawnBossLaser(
			FVector(X, Encounter->GetArenaCenter().Y, Encounter->GetArenaCenter().Z + 20.0f), Spec);
	}

	Schedule(0.62f, [this]() { FireProjectiles(); });
}

void USideScrollingBossLaneLaserState::FireProjectiles()
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	if (!Encounter)
	{
		return;
	}

	const int32 SafeStart = (WaveIndex * 2 + Encounter->GetEffectiveCycleIndex()) % 6;
	for (int32 Lane = 0; Lane < 7; ++Lane)
	{
		if (Lane == SafeStart || Lane == SafeStart + 1)
		{
			continue;
		}

		const float X = Encounter->GetArenaCenter().X
			+ FMath::Lerp(-Encounter->GetArenaHalfWidth() + 180.0f,
				Encounter->GetArenaHalfWidth() - 180.0f, Lane / 6.0f);
		Encounter->SpawnBossProjectile(
			FVector(X, Encounter->GetArenaCenter().Y, Encounter->GetArenaCenter().Z + 1750.0f),
			FVector::DownVector,
			720.0f + FMath::Min(Encounter->GetEffectiveCycleIndex() - 1, 3) * 40.0f);
	}

	++WaveIndex;
	if (WaveIndex < WaveCount)
	{
		Schedule(0.8f, [this]() { WarnWave(); });
	}
	else
	{
		Schedule(0.9f, [Encounter]()
		{
			Encounter->TransitionTo(USideScrollingBossPlatformLaserState::StaticClass());
		});
	}
}

void USideScrollingBossPlatformLaserState::Enter()
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	if (!Encounter)
	{
		return;
	}

	Encounter->SetStatePresentation(
		ESideScrollingBossEncounterState::Attacking, ESideScrollingBossPattern::HorizontalPlatforms);
	PulseIndex = 0;
	Encounter->DeployPlatforms(0);
	Schedule(0.75f, [this]() { FirePulse(); });
}

void USideScrollingBossPlatformLaserState::Exit()
{
	if (ASideScrollingBossEncounter* Encounter = GetContext())
	{
		Encounter->RetractPlatforms(0.45f);
	}
	Super::Exit();
}

void USideScrollingBossPlatformLaserState::FirePulse()
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	if (!Encounter)
	{
		return;
	}

	const int32 FormationIndex = PulseIndex % 2;
	Encounter->MovePlatformsToFormation(FormationIndex, 0.75f);

	FSideScrollingBossLaserSpec Spec;
	Spec.Orientation = ESideScrollingBossLaserOrientation::Horizontal;
	Spec.Length = Encounter->GetArenaHalfWidth() * 2.0f;
	Spec.Thickness = 90.0f;
	Spec.TelegraphDuration = 1.1f;
	Spec.ActiveDuration = 0.45f;
	Spec.Damage = 2.0f;

	const FVector Start = Encounter->GetArenaCenter()
		+ FVector(-Encounter->GetArenaHalfWidth(), 0.0f, 55.0f);
	Encounter->SpawnBossLaser(Start, Spec);

	if (Encounter->GetEffectiveCycleIndex() >= 3 && PulseIndex == 1)
	{
		Encounter->SetStatePresentation(
			ESideScrollingBossEncounterState::Attacking, ESideScrollingBossPattern::Crossfire);
		SpawnCrossfireColumns(FormationIndex);
	}

	++PulseIndex;
	if (PulseIndex < 2)
	{
		Schedule(1.85f, [this]() { FirePulse(); });
	}
	else
	{
		Schedule(1.9f, [Encounter]()
		{
			Encounter->TransitionTo(USideScrollingBossSweepLaserState::StaticClass());
		});
	}
}

void USideScrollingBossPlatformLaserState::SpawnCrossfireColumns(int32 FormationIndex)
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	if (!Encounter)
	{
		return;
	}

	const TArray<FVector> SafeLocations = Encounter->GetPlatformFormationLocations(FormationIndex);
	for (int32 Lane = 0; Lane < 7; ++Lane)
	{
		const float X = Encounter->GetArenaCenter().X
			+ FMath::Lerp(-Encounter->GetArenaHalfWidth() + 180.0f,
				Encounter->GetArenaHalfWidth() - 180.0f, Lane / 6.0f);

		const bool bSafeLane = SafeLocations.ContainsByPredicate(
			[X](const FVector& SafeLocation)
			{
				return FMath::Abs(SafeLocation.X - X) < 330.0f;
			});
		if (bSafeLane)
		{
			continue;
		}

		FSideScrollingBossLaserSpec Spec;
		Spec.Orientation = ESideScrollingBossLaserOrientation::Vertical;
		Spec.Length = 1750.0f;
		Spec.Thickness = 50.0f;
		Spec.TelegraphDuration = 1.1f;
		Spec.ActiveDuration = 0.35f;
		Spec.Damage = 1.0f;
		Encounter->SpawnBossLaser(
			FVector(X, Encounter->GetArenaCenter().Y, Encounter->GetArenaCenter().Z + 20.0f), Spec);
	}
}

void USideScrollingBossSweepLaserState::Enter()
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	ASideScrollingBossCube* Boss = Encounter ? Encounter->GetBossCube() : nullptr;
	if (!Boss)
	{
		return;
	}

	Encounter->SetStatePresentation(
		ESideScrollingBossEncounterState::Attacking, ESideScrollingBossPattern::Sweep);

	const float SweepDuration = FMath::Max(
		2.0f, 2.5f - (Encounter->GetEffectiveCycleIndex() - 1) * 0.15f);
	FSideScrollingBossLaserSpec Spec;
	Spec.Length = 2750.0f;
	Spec.Thickness = 95.0f;
	Spec.TelegraphDuration = 1.25f;
	Spec.ActiveDuration = SweepDuration;
	Spec.Damage = 2.0f;

	if (ASideScrollingBossLaser* Laser = Encounter->SpawnBossLaser(Boss->GetActorLocation(), Spec))
	{
		// Telegraph vertically, then rotate through every point until the beam is horizontal.
		Laser->SetRotationSweep(-90.0f, 0.0f);
	}

	Schedule(1.25f + SweepDuration + 0.7f, [Encounter]()
	{
		Encounter->TransitionTo(USideScrollingBossExhaustedState::StaticClass());
	});
}

void USideScrollingBossExhaustedState::Enter()
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	ASideScrollingBossCube* Boss = Encounter ? Encounter->GetBossCube() : nullptr;
	if (!Boss)
	{
		return;
	}

	Encounter->SetStatePresentation(
		ESideScrollingBossEncounterState::Exhausted, ESideScrollingBossPattern::None);
	Encounter->ClearBossHazards();
	Encounter->RetractPlatforms(0.35f);
	Boss->SetFlightMode(false);
	Boss->SetDamageable(false);
	Boss->MoveToLocation(Encounter->GetArenaCenter() + FVector(0.0f, 0.0f, 90.0f), 0.65f);
	bDamageEnabled = false;
	Schedule(0.68f, [this]() { EnableDamage(); });
}

void USideScrollingBossExhaustedState::Exit()
{
	if (ASideScrollingBossEncounter* Encounter = GetContext())
	{
		if (ASideScrollingBossCube* Boss = Encounter->GetBossCube())
		{
			Boss->SetDamageable(false);
		}
	}
	Super::Exit();
}

void USideScrollingBossExhaustedState::EnableDamage()
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	ASideScrollingBossCube* Boss = Encounter ? Encounter->GetBossCube() : nullptr;
	if (!Boss)
	{
		return;
	}

	StartHealth = Boss->GetHealthComponent()->GetCurrentHealth();
	bDamageEnabled = true;
	Boss->SetDamageable(true);
	Schedule(Encounter->GetExhaustedWindowDuration(), [this]() { EndWindow(); });
}

void USideScrollingBossExhaustedState::EndWindow()
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	ASideScrollingBossCube* Boss = Encounter ? Encounter->GetBossCube() : nullptr;
	if (!Boss)
	{
		return;
	}

	Boss->SetDamageable(false);
	Boss->SetFlightMode(true);
	Boss->MoveToLocation(Encounter->GetArenaCenter() + FVector(0.0f, 0.0f, 1100.0f), 0.7f);
	Schedule(0.9f, [Encounter]()
	{
		Encounter->TransitionTo(USideScrollingBossFanVolleyState::StaticClass());
	});
}

void USideScrollingBossExhaustedState::HandleBossHealthChanged(float CurrentHealth, float MaxHealth)
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	if (!Encounter || !bDamageEnabled || MaxHealth <= 0.0f)
	{
		return;
	}

	if (Encounter->UsesStoryForcedLoss() && CurrentHealth / MaxHealth <= 0.2f)
	{
		Encounter->TransitionTo(USideScrollingBossFinaleState::StaticClass());
		return;
	}

	if (StartHealth - CurrentHealth >= Encounter->GetDamagePerExhaustedWindow())
	{
		EndWindow();
	}
}

void USideScrollingBossFinaleState::Enter()
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	if (!Encounter)
	{
		return;
	}

	Encounter->BeginFinalePresentation();
	Schedule(2.0f, [Encounter]() { Encounter->ReturnToArenaCamera(); });
	Schedule(3.0f, [Encounter]() { Encounter->FireFinalLaser(); });
}

void USideScrollingBossDefeatState::Enter()
{
	ASideScrollingBossEncounter* Encounter = GetContext();
	if (!Encounter)
	{
		return;
	}

	Encounter->BeginDefeatPresentation();
	Schedule(1.25f, [Encounter]() { Encounter->FinishDefeatFade(); });
}
