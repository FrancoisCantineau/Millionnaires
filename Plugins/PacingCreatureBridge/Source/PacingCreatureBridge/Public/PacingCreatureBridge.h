#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PacingCreatureBridge.generated.h"

class UPacingDirectorSubsystem;

/**
 * Creatures <-> pacing: bolder as the tension rises, and for a while when nothing has happened for too
 * long; shyer when the player is in a bad way. It only changes their aggression, never spawns one.
 * Tuning in DefaultGame.ini, section [/Script/PacingCreatureBridge.PacingCreatureBridge].
 */
UCLASS(Config = Game)
class PACINGCREATUREBRIDGE_API UPacingCreatureBridge : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Aggression added at the end of a rise. */
	UPROPERTY(Config)
	float RiseBoost = 0.15f;

	/** Aggression added when nothing has happened for too long. */
	UPROPERTY(Config)
	float NudgeBoost = 0.25f;

	UPROPERTY(Config)
	float NudgeBoostSeconds = 45.f;

	/** First silence of a row that reaches them. Before it, a sound is enough. */
	UPROPERTY(Config)
	int32 NudgeFromLevel = 2;

	/** Aggression taken off for a player in the worst state. */
	UPROPERTY(Config)
	float StrainRelief = 0.2f;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleNudge(int32 Level, bool& bHandled);

	TWeakObjectPtr<UPacingDirectorSubsystem> Director;
	FDelegateHandle NudgeHandle;
	float NudgeLeft = 0.f;
	float Applied = 0.f;
};
