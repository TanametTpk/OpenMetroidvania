// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"
#include "Variant_SideScrolling/Companion/DemonLordCompanionSubsystem.h"

#include <limits>

namespace
{
	UDemonLordCompanionSubsystem* MakeTestSubsystem()
	{
		UGameInstance* GameInstance = NewObject<UGameInstance>();
		return NewObject<UDemonLordCompanionSubsystem>(GameInstance);
	}

	void SpendAllHeart(FAutomationTestBase& Test, UDemonLordCompanionSubsystem* Subsystem)
	{
		for (int32 UseIndex = 0; UseIndex < 5; ++UseIndex)
		{
			Test.TestTrue(TEXT("Assist cost commits"), Subsystem->CommitAssistCost());
		}
	}

	UDemonLordCompanionSubsystem* MakeAlliedSubsystemAtHeart(
		FAutomationTestBase& Test,
		const float Heart)
	{
		UDemonLordCompanionSubsystem* Subsystem = MakeTestSubsystem();
		Test.TestTrue(TEXT("Boundary test companion recruits"), Subsystem->UnlockCompanion());
		SpendAllHeart(Test, Subsystem);
		Test.TestEqual(
			TEXT("Boundary test restores requested heart"),
			Subsystem->TryAddHeart(Heart, TEXT("Test"), true),
			Heart);
		return Subsystem;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCompanionAssistEconomyTest,
	"OpenMetroidvania.Companion.AssistEconomy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCompanionAssistEconomyTest::RunTest(const FString& Parameters)
{
	UDemonLordCompanionSubsystem* Subsystem = MakeTestSubsystem();
	TestNotNull(TEXT("Test subsystem is created"), Subsystem);
	if (!Subsystem)
	{
		return false;
	}

	TestTrue(TEXT("Locked companion can be recruited"), Subsystem->UnlockCompanion());
	TestFalse(TEXT("Recruitment is idempotent"), Subsystem->UnlockCompanion());

	ECompanionAssistTier Tier = ECompanionAssistTier::Low;
	TestTrue(TEXT("Full heart allows assist"), Subsystem->TryGetAssistTier(Tier));
	TestEqual(TEXT("100 heart is high tier"), Tier, ECompanionAssistTier::High);

	TestTrue(TEXT("First cost commits"), Subsystem->CommitAssistCost());
	TestEqual(TEXT("First cost leaves 80 heart"), Subsystem->GetSnapshot().Heart, 80.0f);
	TestTrue(TEXT("80 heart allows assist"), Subsystem->TryGetAssistTier(Tier));
	TestEqual(TEXT("80 heart remains high tier"), Tier, ECompanionAssistTier::High);

	TestTrue(TEXT("Second cost commits"), Subsystem->CommitAssistCost());
	TestTrue(TEXT("60 heart allows assist"), Subsystem->TryGetAssistTier(Tier));
	TestEqual(TEXT("60 heart is medium tier"), Tier, ECompanionAssistTier::Medium);

	TestTrue(TEXT("Third cost commits"), Subsystem->CommitAssistCost());
	TestTrue(TEXT("40 heart allows assist"), Subsystem->TryGetAssistTier(Tier));
	TestEqual(TEXT("40 heart remains medium tier"), Tier, ECompanionAssistTier::Medium);

	TestTrue(TEXT("Fourth cost commits"), Subsystem->CommitAssistCost());
	TestTrue(TEXT("20 heart allows final assist"), Subsystem->TryGetAssistTier(Tier));
	TestEqual(TEXT("20 heart is low tier"), Tier, ECompanionAssistTier::Low);

	TestTrue(TEXT("Fifth cost commits"), Subsystem->CommitAssistCost());
	const FCompanionSnapshot Pending = Subsystem->GetSnapshot();
	TestEqual(TEXT("Five uses consume all heart"), Pending.Heart, 0.0f);
	TestEqual(TEXT("Zero heart schedules rebellion"), Pending.State, ECompanionBondState::RebellionPending);
	TestFalse(TEXT("Pending companion cannot assist"), Subsystem->TryGetAssistTier(Tier));
	TestFalse(TEXT("Pending companion cannot pay again"), Subsystem->CommitAssistCost());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCompanionAssistTierBoundariesTest,
	"OpenMetroidvania.Companion.AssistTierBoundaries",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCompanionAssistTierBoundariesTest::RunTest(const FString& Parameters)
{
	struct FTierCase
	{
		float Heart;
		ECompanionAssistTier ExpectedTier;
	};

	const FTierCase Cases[] = {
		{ 67.0f, ECompanionAssistTier::High },
		{ 66.0f, ECompanionAssistTier::Medium },
		{ 34.0f, ECompanionAssistTier::Medium },
		{ 33.0f, ECompanionAssistTier::Low },
		{ 1.0f, ECompanionAssistTier::Low }
	};

	for (const FTierCase& TestCase : Cases)
	{
		UDemonLordCompanionSubsystem* Subsystem = MakeAlliedSubsystemAtHeart(*this, TestCase.Heart);
		ECompanionAssistTier ActualTier = ECompanionAssistTier::Low;
		TestTrue(
			*FString::Printf(TEXT("%.0f heart permits assist"), TestCase.Heart),
			Subsystem->TryGetAssistTier(ActualTier));
		TestEqual(
			*FString::Printf(TEXT("%.0f heart selects expected tier"), TestCase.Heart),
			ActualTier,
			TestCase.ExpectedTier);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCompanionGiftAndResolutionTest,
	"OpenMetroidvania.Companion.GiftsAndResolution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCompanionGiftAndResolutionTest::RunTest(const FString& Parameters)
{
	UDemonLordCompanionSubsystem* Subsystem = MakeTestSubsystem();
	TestTrue(TEXT("Companion recruits"), Subsystem->UnlockCompanion());
	SpendAllHeart(*this, Subsystem);

	TestEqual(
		TEXT("Gift cannot cancel pending without caller permission"),
		Subsystem->TryAddHeart(20.0f, TEXT("Sushi"), false),
		0.0f);
	TestEqual(
		TEXT("Permitted gift restores 20 heart"),
		Subsystem->TryAddHeart(20.0f, TEXT("Sushi"), true),
		20.0f);
	TestEqual(TEXT("Gift cancels pending rebellion"), Subsystem->GetSnapshot().State, ECompanionBondState::Allied);
	TestEqual(TEXT("Oversized gift only accepts available capacity"), Subsystem->TryAddHeart(500.0f, TEXT("Sushi"), false), 80.0f);
	TestEqual(TEXT("Gift at full heart is rejected"), Subsystem->TryAddHeart(20.0f, TEXT("Sushi"), false), 0.0f);

	SpendAllHeart(*this, Subsystem);
	TestTrue(TEXT("Pending rebellion can resolve as a win"), Subsystem->ResolveRebellionWin());
	const FCompanionSnapshot Won = Subsystem->GetSnapshot();
	TestEqual(TEXT("Win restores allied state"), Won.State, ECompanionBondState::Allied);
	TestEqual(TEXT("Win restores 40 heart"), Won.Heart, 40.0f);
	TestEqual(TEXT("Win advances rebellion count"), Won.RebellionCount, 1);
	TestFalse(TEXT("Win cannot resolve twice"), Subsystem->ResolveRebellionWin());

	TestTrue(TEXT("First assist after win commits"), Subsystem->CommitAssistCost());
	TestTrue(TEXT("Second assist after win commits"), Subsystem->CommitAssistCost());
	TestTrue(TEXT("Rebellion loss resolves from pending"), Subsystem->ResolveRebellionLoss());
	TestEqual(TEXT("Loss is permanent state"), Subsystem->GetSnapshot().State, ECompanionBondState::Lost);
	TestEqual(TEXT("Lost companion rejects gifts"), Subsystem->TryAddHeart(100.0f, TEXT("Sushi"), true), 0.0f);
	TestFalse(TEXT("Lost companion rejects recruitment"), Subsystem->UnlockCompanion());
	TestFalse(TEXT("Lost companion rejects assist"), Subsystem->CommitAssistCost());
	TestFalse(TEXT("Lost companion cannot resolve as a later win"), Subsystem->ResolveRebellionWin());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCompanionStateGuardAndGiftInputTest,
	"OpenMetroidvania.Companion.StateGuardsAndGiftInput",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCompanionStateGuardAndGiftInputTest::RunTest(const FString& Parameters)
{
	UDemonLordCompanionSubsystem* Subsystem = MakeTestSubsystem();
	const FCompanionSnapshot LockedBefore = Subsystem->GetSnapshot();

	ECompanionAssistTier Tier = ECompanionAssistTier::High;
	TestFalse(TEXT("Locked companion rejects tier lookup"), Subsystem->TryGetAssistTier(Tier));
	TestFalse(TEXT("Locked companion rejects assist payment"), Subsystem->CommitAssistCost());
	TestEqual(TEXT("Locked companion rejects gifts"), Subsystem->TryAddHeart(10.0f, TEXT("Sushi"), true), 0.0f);
	TestFalse(TEXT("Locked companion rejects rebellion win"), Subsystem->ResolveRebellionWin());
	TestFalse(TEXT("Locked companion rejects rebellion loss"), Subsystem->ResolveRebellionLoss());
	const FCompanionSnapshot LockedAfter = Subsystem->GetSnapshot();
	TestEqual(TEXT("Rejected locked operations preserve state"), LockedAfter.State, LockedBefore.State);
	TestEqual(TEXT("Rejected locked operations preserve heart"), LockedAfter.Heart, LockedBefore.Heart);

	TestTrue(TEXT("Companion recruits for gift input checks"), Subsystem->UnlockCompanion());
	TestTrue(TEXT("Assist creates gift capacity"), Subsystem->CommitAssistCost());
	const float HeartBeforeInvalidGifts = Subsystem->GetSnapshot().Heart;
	TestEqual(TEXT("Zero gift is rejected"), Subsystem->TryAddHeart(0.0f, TEXT("Sushi"), false), 0.0f);
	TestEqual(TEXT("Negative gift is rejected"), Subsystem->TryAddHeart(-1.0f, TEXT("Sushi"), false), 0.0f);
	TestEqual(
		TEXT("NaN gift is rejected"),
		Subsystem->TryAddHeart(std::numeric_limits<float>::quiet_NaN(), TEXT("Sushi"), false),
		0.0f);
	TestEqual(
		TEXT("Infinite gift is rejected"),
		Subsystem->TryAddHeart(std::numeric_limits<float>::infinity(), TEXT("Sushi"), false),
		0.0f);
	TestEqual(TEXT("Invalid gifts preserve heart"), Subsystem->GetSnapshot().Heart, HeartBeforeInvalidGifts);

	TestEqual(TEXT("Fractional gift reports accepted amount"), Subsystem->TryAddHeart(10.5f, TEXT("Sushi"), false), 10.5f);
	TestEqual(TEXT("Fractional gift changes heart exactly"), Subsystem->GetSnapshot().Heart, 90.5f);
	TestEqual(TEXT("Gift reports only remaining capacity"), Subsystem->TryAddHeart(20.0f, TEXT("Sushi"), false), 9.5f);
	TestEqual(TEXT("Gift remains clamped to max heart"), Subsystem->GetSnapshot().Heart, 100.0f);

	UDemonLordCompanionSubsystem* LowHeartSubsystem = MakeAlliedSubsystemAtHeart(*this, 0.5f);
	TestTrue(TEXT("Sub-cost positive heart still permits one assist"), LowHeartSubsystem->TryGetAssistTier(Tier));
	TestTrue(TEXT("Sub-cost heart can be spent atomically"), LowHeartSubsystem->CommitAssistCost());
	const FCompanionSnapshot Pending = LowHeartSubsystem->GetSnapshot();
	TestEqual(TEXT("Sub-cost assist clamps heart to zero"), Pending.Heart, 0.0f);
	TestEqual(TEXT("Sub-cost assist schedules rebellion"), Pending.State, ECompanionBondState::RebellionPending);
	return true;
}

#endif
