#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/WorldSubsystem.h"
#include "StealthDialogueBridge.generated.h"

/** Project Settings > Game > Stealth: Radio. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Stealth: Radio"))
class STEALTHDIALOGUEBRIDGE_API UStealthRadioSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UStealthRadioSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** For the AI, while somebody talks on the player's radio. */
	UPROPERTY(Config, EditAnywhere, Category = "Radio", meta = (ClampMin = "0.0"))
	float Loudness = 0.3f;

	/** Crouched or hidden, the player turns the volume down. */
	UPROPERTY(Config, EditAnywhere, Category = "Radio", meta = (ClampMin = "0.0"))
	float QuietLoudness = 0.08f;

	UPROPERTY(Config, EditAnywhere, Category = "Radio", meta = (ClampMin = "0.2", Units = "s"))
	float Interval = 1.5f;

	/** Channels that come out of the ship's speakers, not out of the player's radio. */
	UPROPERTY(Config, EditAnywhere, Category = "Radio")
	TArray<FName> SpeakerChannels;
};

/** Radio <-> stealth: a voice in the earpiece is heard around the player too. */
UCLASS()
class STEALTHDIALOGUEBRIDGE_API UStealthDialogueBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Check() const;

	FTimerHandle Timer;
};
