// Copyright Epic Games, Inc. All Rights Reserved.

#include "Variant_SideScrolling/Companion/DemonLordCompanionSubsystem.h"

#include "Kismet/GameplayStatics.h"
#include "OpenMetroidvania.h"
#include "Variant_SideScrolling/Companion/CompanionSaveGame.h"

namespace
{
	const FString CompanionSaveSlot = TEXT("OpenMetroidvania_Companion");
	constexpr int32 CompanionSaveUserIndex = 0;

	bool IsKnownBondState(const ECompanionBondState State)
	{
		switch (State)
		{
		case ECompanionBondState::Locked:
		case ECompanionBondState::Allied:
		case ECompanionBondState::RebellionPending:
		case ECompanionBondState::Lost:
			return true;
		default:
			return false;
		}
	}
}

void UDemonLordCompanionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Snapshot = MakeDefaultSnapshot();
	LoadProgress();
	bPersistenceEnabled = true;
}

void UDemonLordCompanionSubsystem::Deinitialize()
{
	bPersistenceEnabled = false;
	Super::Deinitialize();
}

FCompanionSnapshot UDemonLordCompanionSubsystem::GetSnapshot() const
{
	return Snapshot;
}

bool UDemonLordCompanionSubsystem::TryGetAssistTier(ECompanionAssistTier& OutTier) const
{
	if (Snapshot.State != ECompanionBondState::Allied || Snapshot.Heart <= 0.0f)
	{
		return false;
	}

	OutTier = DetermineAssistTier(Snapshot.Heart);
	return true;
}

bool UDemonLordCompanionSubsystem::UnlockCompanion()
{
	if (Snapshot.State != ECompanionBondState::Locked)
	{
		return false;
	}

	FCompanionSnapshot Next = Snapshot;
	Next.State = ECompanionBondState::Allied;
	Next.Heart = MaxHeartValue;
	return CommitSnapshot(Next);
}

bool UDemonLordCompanionSubsystem::CommitAssistCost()
{
	if (Snapshot.State != ECompanionBondState::Allied || Snapshot.Heart <= 0.0f)
	{
		return false;
	}

	FCompanionSnapshot Next = Snapshot;
	Next.Heart = FMath::Max(0.0f, Next.Heart - AssistHeartCost);
	if (Next.Heart <= 0.0f)
	{
		Next.Heart = 0.0f;
		Next.State = ECompanionBondState::RebellionPending;
	}

	return CommitSnapshot(Next);
}

float UDemonLordCompanionSubsystem::TryAddHeart(
	const float Amount,
	const FName Source,
	const bool bAllowPendingCancel)
{
	if (!FMath::IsFinite(Amount) || Amount <= 0.0f)
	{
		return 0.0f;
	}

	const bool bIsAllied = Snapshot.State == ECompanionBondState::Allied;
	const bool bCanCancelPending =
		Snapshot.State == ECompanionBondState::RebellionPending && bAllowPendingCancel;
	if (!bIsAllied && !bCanCancelPending)
	{
		return 0.0f;
	}

	const float NewHeart = FMath::Clamp(Snapshot.Heart + Amount, 0.0f, MaxHeartValue);
	const float AcceptedAmount = NewHeart - Snapshot.Heart;
	if (AcceptedAmount <= 0.0f)
	{
		return 0.0f;
	}

	FCompanionSnapshot Next = Snapshot;
	Next.Heart = NewHeart;
	if (bCanCancelPending)
	{
		Next.State = ECompanionBondState::Allied;
	}

	if (!CommitSnapshot(Next))
	{
		return 0.0f;
	}

	UE_LOG(
		LogOpenMetroidvania,
		Verbose,
		TEXT("Companion accepted %.1f heart from '%s'."),
		AcceptedAmount,
		*Source.ToString());
	return AcceptedAmount;
}

bool UDemonLordCompanionSubsystem::ResolveRebellionWin()
{
	if (Snapshot.State != ECompanionBondState::RebellionPending)
	{
		return false;
	}

	FCompanionSnapshot Next = Snapshot;
	Next.State = ECompanionBondState::Allied;
	Next.Heart = RebellionWinHeart;
	if (Next.RebellionCount < MAX_int32)
	{
		++Next.RebellionCount;
	}
	return CommitSnapshot(Next);
}

bool UDemonLordCompanionSubsystem::ResolveRebellionLoss()
{
	if (Snapshot.State != ECompanionBondState::RebellionPending)
	{
		return false;
	}

	FCompanionSnapshot Next = Snapshot;
	Next.State = ECompanionBondState::Lost;
	Next.Heart = 0.0f;
	return CommitSnapshot(Next);
}

bool UDemonLordCompanionSubsystem::ResetProgressForDevelopment()
{
#if UE_BUILD_SHIPPING
	return false;
#else
	if (bPersistenceEnabled
		&& UGameplayStatics::DoesSaveGameExist(CompanionSaveSlot, CompanionSaveUserIndex)
		&& !UGameplayStatics::DeleteGameInSlot(CompanionSaveSlot, CompanionSaveUserIndex))
	{
		UE_LOG(LogOpenMetroidvania, Error, TEXT("Could not delete companion save data."));
		return false;
	}

	Snapshot = MakeDefaultSnapshot();
	OnCompanionSnapshotChanged.Broadcast(Snapshot);
	return true;
#endif
}

FCompanionSnapshot UDemonLordCompanionSubsystem::MakeDefaultSnapshot()
{
	FCompanionSnapshot Default;
	Default.State = ECompanionBondState::Locked;
	Default.Heart = MaxHeartValue;
	Default.MaxHeart = MaxHeartValue;
	Default.RebellionCount = 0;
	return Default;
}

FCompanionSnapshot UDemonLordCompanionSubsystem::NormalizeSnapshot(const FCompanionSnapshot& Candidate)
{
	if (!IsKnownBondState(Candidate.State))
	{
		return MakeDefaultSnapshot();
	}

	FCompanionSnapshot Normalized = Candidate;
	Normalized.MaxHeart = MaxHeartValue;
	Normalized.RebellionCount = FMath::Max(0, Normalized.RebellionCount);
	Normalized.Heart = FMath::IsFinite(Normalized.Heart)
		? FMath::Clamp(Normalized.Heart, 0.0f, MaxHeartValue)
		: 0.0f;

	switch (Normalized.State)
	{
	case ECompanionBondState::Locked:
		Normalized.Heart = MaxHeartValue;
		Normalized.RebellionCount = 0;
		break;
	case ECompanionBondState::Allied:
		if (Normalized.Heart <= 0.0f)
		{
			Normalized.Heart = 0.0f;
			Normalized.State = ECompanionBondState::RebellionPending;
		}
		break;
	case ECompanionBondState::RebellionPending:
	case ECompanionBondState::Lost:
		Normalized.Heart = 0.0f;
		break;
	default:
		break;
	}
	return Normalized;
}

ECompanionAssistTier UDemonLordCompanionSubsystem::DetermineAssistTier(const float Heart)
{
	if (Heart >= 67.0f)
	{
		return ECompanionAssistTier::High;
	}
	if (Heart >= 34.0f)
	{
		return ECompanionAssistTier::Medium;
	}
	return ECompanionAssistTier::Low;
}

void UDemonLordCompanionSubsystem::LoadProgress()
{
	if (!UGameplayStatics::DoesSaveGameExist(CompanionSaveSlot, CompanionSaveUserIndex))
	{
		return;
	}

	const UCompanionSaveGame* Save = Cast<UCompanionSaveGame>(
		UGameplayStatics::LoadGameFromSlot(CompanionSaveSlot, CompanionSaveUserIndex));
	if (!Save)
	{
		UE_LOG(LogOpenMetroidvania, Warning, TEXT("Companion save data has an unexpected class; using defaults."));
		return;
	}
	if (Save->Version != UCompanionSaveGame::CurrentVersion)
	{
		UE_LOG(
			LogOpenMetroidvania,
			Warning,
			TEXT("Unsupported companion save version %d; expected %d. Using defaults."),
			Save->Version,
			UCompanionSaveGame::CurrentVersion);
		return;
	}

	FCompanionSnapshot Loaded;
	Loaded.State = Save->State;
	Loaded.Heart = Save->Heart;
	Loaded.MaxHeart = MaxHeartValue;
	Loaded.RebellionCount = Save->RebellionCount;
	Snapshot = NormalizeSnapshot(Loaded);
}

bool UDemonLordCompanionSubsystem::SaveProgress(
	const FCompanionSnapshot& Candidate) const
{
	if (!bPersistenceEnabled)
	{
		return true;
	}

	UCompanionSaveGame* Save = Cast<UCompanionSaveGame>(
		UGameplayStatics::CreateSaveGameObject(UCompanionSaveGame::StaticClass()));
	if (!Save)
	{
		UE_LOG(LogOpenMetroidvania, Error, TEXT("Could not create companion save data."));
		return false;
	}

	Save->Version = UCompanionSaveGame::CurrentVersion;
	Save->State = Candidate.State;
	Save->Heart = Candidate.Heart;
	Save->RebellionCount = Candidate.RebellionCount;
	if (!UGameplayStatics::SaveGameToSlot(Save, CompanionSaveSlot, CompanionSaveUserIndex))
	{
		UE_LOG(LogOpenMetroidvania, Error, TEXT("Could not persist companion save data."));
		return false;
	}
	return true;
}

bool UDemonLordCompanionSubsystem::CommitSnapshot(
	const FCompanionSnapshot& NewSnapshot)
{
	const FCompanionSnapshot Normalized = NormalizeSnapshot(NewSnapshot);
	if (!SaveProgress(Normalized))
	{
		return false;
	}

	Snapshot = Normalized;
	OnCompanionSnapshotChanged.Broadcast(Snapshot);
	return true;
}
