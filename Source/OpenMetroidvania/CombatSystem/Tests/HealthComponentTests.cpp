// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "HealthComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatHealthDamageTest,
	"OpenMetroidvania.Combat.Health.DamageAndHealing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatHealthDamageTest::RunTest(const FString& Parameters)
{
	UHealthComponent* Health = NewObject<UHealthComponent>();
	Health->SetMaxHealth(5.0f);
	Health->SetTeam(ECombatTeam::Player);

	FCombatHitData EnemyHit;
	EnemyHit.SourceTeam = ECombatTeam::Enemy;
	EnemyHit.Damage = 2.0f;

	TestEqual(TEXT("Damage is applied"), Health->ApplyHit(EnemyHit), 2.0f);
	TestEqual(TEXT("Current health is reduced"), Health->GetCurrentHealth(), 3.0f);
	TestEqual(TEXT("Healing is clamped to max"), Health->Heal(20.0f, nullptr), 2.0f);
	TestEqual(TEXT("Health returns to max"), Health->GetCurrentHealth(), 5.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCombatHealthRulesTest,
	"OpenMetroidvania.Combat.Health.TeamsAndDeath",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatHealthRulesTest::RunTest(const FString& Parameters)
{
	UHealthComponent* Health = NewObject<UHealthComponent>();
	Health->SetMaxHealth(3.0f);
	Health->SetTeam(ECombatTeam::Enemy);
	int32 DeathNotificationCount = 0;
	Health->OnDeathNative.AddLambda(
		[&DeathNotificationCount](const FCombatHitData&)
		{
			++DeathNotificationCount;
		});

	FCombatHitData FriendlyHit;
	FriendlyHit.SourceTeam = ECombatTeam::Enemy;
	FriendlyHit.Damage = 1.0f;
	TestEqual(TEXT("Friendly fire is rejected"), Health->ApplyHit(FriendlyHit), 0.0f);

	FCombatHitData PlayerHit;
	PlayerHit.SourceTeam = ECombatTeam::Player;
	PlayerHit.Damage = 10.0f;
	TestEqual(TEXT("Damage is clamped to remaining health"), Health->ApplyHit(PlayerHit), 3.0f);
	TestFalse(TEXT("Component is dead"), Health->IsAlive());
	TestEqual(TEXT("Death is broadcast once"), DeathNotificationCount, 1);
	TestEqual(TEXT("Additional damage is rejected after death"), Health->ApplyHit(PlayerHit), 0.0f);
	TestEqual(TEXT("Additional damage does not rebroadcast death"), DeathNotificationCount, 1);
	return true;
}

#endif
