#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PacingAtmosphereBridge.generated.h"

class UPacingDirectorSubsystem;

/**
 * Fear <-> pacing. Two clocks would fight: while this bridge is there, the phases of Atmosphere
 * (Event.Atmosphere.BuildUp / Peak / Lull, scares, music) are those of the director.
 *  - the fear of the player is the measure of how hard the moment is;
 *  - a rise puts a little unease under everything, for the ambience to swell;
 *  - too long a silence gets a scare sound, never in a refuge.
 * Tuning in DefaultGame.ini, section [/Script/PacingAtmosphereBridge.PacingAtmosphereBridge].
 */
UCLASS(Config = Game)
class PACINGATMOSPHEREBRIDGE_API UPacingAtmosphereBridge : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Tension at the end of a rise with nothing in sight. */
	UPROPERTY(Config)
	float RiseUnease = 0.12f;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleNudge(int32 Level, bool& bHandled);

	TWeakObjectPtr<UPacingDirectorSubsystem> Director;
	TWeakObjectPtr<class UTensionSubsystem> Tension;
	FDelegateHandle NudgeHandle;
};
