// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SideScrollingBossState.generated.h"

class ASideScrollingBossEncounter;

/**
 * Base State object for the Demon Lord encounter.
 * Every concrete state owns and cancels its own timers.
 */
UCLASS(Abstract)
class OPENMETROIDVANIA_API USideScrollingBossState : public UObject
{
	GENERATED_BODY()

public:
	void Initialize(ASideScrollingBossEncounter* InContext);
	virtual void Enter() PURE_VIRTUAL(USideScrollingBossState::Enter,);
	virtual void Exit();
	virtual void HandleBossHealthChanged(float CurrentHealth, float MaxHealth) {}

protected:
	void Schedule(float Delay, TFunction<void()> Action);
	ASideScrollingBossEncounter* GetContext() const { return Context; }

private:
	UPROPERTY(Transient)
	TObjectPtr<ASideScrollingBossEncounter> Context;

	TArray<FTimerHandle> StateTimers;
};

UCLASS()
class OPENMETROIDVANIA_API USideScrollingBossIntroState : public USideScrollingBossState
{
	GENERATED_BODY()

public:
	virtual void Enter() override;
};

UCLASS()
class OPENMETROIDVANIA_API USideScrollingBossFanVolleyState : public USideScrollingBossState
{
	GENERATED_BODY()

public:
	virtual void Enter() override;

private:
	void FireVolley();
	int32 VolleyIndex = 0;
};

UCLASS()
class OPENMETROIDVANIA_API USideScrollingBossLaneLaserState : public USideScrollingBossState
{
	GENERATED_BODY()

public:
	virtual void Enter() override;

private:
	void WarnWave();
	void FireProjectiles();
	int32 WaveIndex = 0;
	int32 WaveCount = 0;
};

UCLASS()
class OPENMETROIDVANIA_API USideScrollingBossPlatformLaserState : public USideScrollingBossState
{
	GENERATED_BODY()

public:
	virtual void Enter() override;
	virtual void Exit() override;

private:
	void FirePulse();
	void SpawnCrossfireColumns(int32 FormationIndex);
	int32 PulseIndex = 0;
};

UCLASS()
class OPENMETROIDVANIA_API USideScrollingBossSweepLaserState : public USideScrollingBossState
{
	GENERATED_BODY()

public:
	virtual void Enter() override;
};

UCLASS()
class OPENMETROIDVANIA_API USideScrollingBossExhaustedState : public USideScrollingBossState
{
	GENERATED_BODY()

public:
	virtual void Enter() override;
	virtual void Exit() override;
	virtual void HandleBossHealthChanged(float CurrentHealth, float MaxHealth) override;

private:
	void EnableDamage();
	void EndWindow();
	float StartHealth = 0.0f;
	bool bDamageEnabled = false;
};

UCLASS()
class OPENMETROIDVANIA_API USideScrollingBossFinaleState : public USideScrollingBossState
{
	GENERATED_BODY()

public:
	virtual void Enter() override;
};

UCLASS()
class OPENMETROIDVANIA_API USideScrollingBossDefeatState : public USideScrollingBossState
{
	GENERATED_BODY()

public:
	virtual void Enter() override;
};
