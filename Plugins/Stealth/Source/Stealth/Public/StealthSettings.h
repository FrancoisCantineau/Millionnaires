#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "StealthSettings.generated.h"

/** Project Settings > Game > Stealth. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Stealth"))
class STEALTH_API UStealthSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UStealthSettings();

	static const UStealthSettings* Get() { return GetDefault<UStealthSettings>(); }

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	// ---- Exposure ----

	/** Light on the player under which they are in the dark (lux). */
	UPROPERTY(Config, EditAnywhere, Category = "Exposure", meta = (ClampMin = "0.0"))
	float DarkLux = 0.1f;

	/** Light on the player from which they are in full view (lux). */
	UPROPERTY(Config, EditAnywhere, Category = "Exposure", meta = (ClampMin = "0.0"))
	float LitLux = 4.f;

	/** Crouched, prone (under the capsule height of a crouch): that much less in view. */
	UPROPERTY(Config, EditAnywhere, Category = "Exposure", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CrouchScale = 0.6f;

	/** Exposure of somebody carrying a lamp at full beam, however dark it is. */
	UPROPERTY(Config, EditAnywhere, Category = "Exposure", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LampExposure = 0.9f;

	/** Added at a run, in proportion under that. */
	UPROPERTY(Config, EditAnywhere, Category = "Exposure", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MovingExposure = 0.25f;

	/** Speed that counts as a run (cm/s): exposure and breath. */
	UPROPERTY(Config, EditAnywhere, Category = "Exposure", meta = (ClampMin = "1.0", Units = "cm/s"))
	float RunSpeed = 450.f;

	// ---- Noise ----

	/** Seconds for the loudest noise just made to fade from the meter. */
	UPROPERTY(Config, EditAnywhere, Category = "Noise", meta = (ClampMin = "0.1", Units = "s"))
	float NoiseFadeSeconds = 1.5f;

	/** Noises that depend on the floor. */
	UPROPERTY(Config, EditAnywhere, Category = "Noise")
	TArray<FName> StepNoises;

	// ---- Breath ----

	/** Longest the player can hold their breath, rested. Out of breath from running: half of it. */
	UPROPERTY(Config, EditAnywhere, Category = "Breath", meta = (ClampMin = "1.0", Units = "s"))
	float BreathSeconds = 9.f;

	UPROPERTY(Config, EditAnywhere, Category = "Breath", meta = (ClampMin = "1.0", Units = "s"))
	float BreathRecoverSeconds = 10.f;

	/** Seconds between two breaths heard in a hiding spot. */
	UPROPERTY(Config, EditAnywhere, Category = "Breath", meta = (ClampMin = "0.5", Units = "s"))
	float BreathInterval = 2.5f;

	/** For the AI: 0.1 is heard a couple of metres away. */
	UPROPERTY(Config, EditAnywhere, Category = "Breath", meta = (ClampMin = "0.0"))
	float BreathLoudness = 0.1f;

	/** The same, out of breath. */
	UPROPERTY(Config, EditAnywhere, Category = "Breath", meta = (ClampMin = "0.0"))
	float PantingLoudness = 0.25f;

	/** Held too long. */
	UPROPERTY(Config, EditAnywhere, Category = "Breath", meta = (ClampMin = "0.0"))
	float GaspLoudness = 0.45f;

	/** Seconds of running to be out of breath, and to get it back. */
	UPROPERTY(Config, EditAnywhere, Category = "Breath", meta = (ClampMin = "1.0", Units = "s"))
	float ExertionSeconds = 8.f;

	// ---- Throwing ----

	UPROPERTY(Config, EditAnywhere, Category = "Throwing", meta = (ClampMin = "0"))
	int32 MaxCarried = 3;

	UPROPERTY(Config, EditAnywhere, Category = "Throwing", meta = (ClampMin = "100.0", Units = "cm/s"))
	float ThrowSpeed = 1100.f;

	/** Added above where the player looks (degrees). */
	UPROPERTY(Config, EditAnywhere, Category = "Throwing", meta = (ClampMin = "0.0", ClampMax = "60.0"))
	float ThrowPitch = 12.f;

	// ---- Hiding ----

	/** Actions refused in a hiding spot (tag or parent tag). Interact is always taken: it gets out. */
	UPROPERTY(Config, EditAnywhere, Category = "Hiding")
	TArray<FName> BlockedWhileHidden;

	/** Input actions that get out of a hiding spot. */
	UPROPERTY(Config, EditAnywhere, Category = "Hiding")
	TArray<FName> LeaveActions;
};
