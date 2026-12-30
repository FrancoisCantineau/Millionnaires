#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "AccessibilitySettings.generated.h"

/** Which colours the player confuses. */
UENUM(BlueprintType)
enum class EAccessibilityColorVision : uint8
{
	Normal,
	/** Green looks weaker (the most common). */
	Deuteranope,
	/** Red looks darker. */
	Protanope,
	/** Blue and yellow are confused (rare). */
	Tritanope
};

/** Which sounds are written on screen. */
UENUM(BlueprintType)
enum class ESoundCueMode : uint8
{
	Off,
	/** Only what threatens the player or asks something of them. */
	Important,
	All
};

UENUM(BlueprintType)
enum class ESoundCueKind : uint8
{
	/** Something that can hurt. Marked with a sign, not only by its colour. */
	Danger,
	/** Something to answer or to know. */
	Alert,
	/** The rest: noises of the place. */
	Ambient
};

/** A sound to write on screen. Fill Sound, or Event. */
USTRUCT(BlueprintType)
struct ACCESSIBILITY_API FSoundCueRule
{
	GENERATED_BODY()

	/** Id given to ReportSound by whoever plays the sounds, or name of the sound asset without its number. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Sound cue")
	FName Sound;

	/** Tag of an event that is heard. Ignored when the tag does not exist (its plugin is absent). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Sound cue")
	FName Event;

	/** Only events with this Name, or a variation of it ("glass" also takes "glass_1"). None: all of them. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Sound cue")
	FName Name;

	/** What is written: the game text "SoundCue.<Cue>". Several rules can share one. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Sound cue")
	FName Cue;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Sound cue")
	ESoundCueKind Kind = ESoundCueKind::Alert;

	/** Not heard, so not written, beyond this distance. 0 = heard from anywhere. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Sound cue", meta = (ClampMin = "0.0", Units = "cm"))
	float MaxDistance = 0.f;
};

/** Something done by holding a key, that a player may prefer to start and stop with one press each. */
USTRUCT(BlueprintType)
struct ACCESSIBILITY_API FAccessibilityHoldAction
{
	GENERATED_BODY()

	/** Input tag. Its name in a menu is the game text "Accessibility.Action.<last word of the tag>". */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Hold")
	FName Action;

	/** Stops when the player stands still (running: moving again means walking). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Hold")
	bool bEndsWhenStill = false;

	/** Stops when something else made the player stand up. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Hold")
	bool bEndsWhenStanding = false;

	/** Pressed once with a gamepad, unless the player prefers to hold (PlayerDevice::WantsPressOnce): a stick is hard to keep pushed in. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Hold")
	bool bOnceWithGamepad = false;
};

/** What the game offers. What each player chose is in UAccessibilityPreferences. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Accessibility"))
class ACCESSIBILITY_API UAccessibilitySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Actions the player may start and stop with one press instead of holding a key. */
	UPROPERTY(Config, EditAnywhere, Category = "Hold", meta = (TitleProperty = "Action"))
	TArray<FAccessibilityHoldAction> HoldActions;

	/** What is left of the flashes when the player asks for fewer of them (0 = none). */
	UPROPERTY(Config, EditAnywhere, Category = "Flashes", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ReducedFlashScale = 0.1f;

	UPROPERTY(Config, EditAnywhere, Category = "Sound cues", meta = (TitleProperty = "Cue"))
	TArray<FSoundCueRule> SoundCues;

	/** The least important ones make room for the others. */
	UPROPERTY(Config, EditAnywhere, Category = "Sound cues", meta = (ClampMin = "1", ClampMax = "12"))
	int32 MaxSoundCues = 6;

	/** Stays that long after the sound was last heard. */
	UPROPERTY(Config, EditAnywhere, Category = "Sound cues", meta = (ClampMin = "0.5", Units = "s"))
	float SoundCueSeconds = 2.5f;

	/** Two sounds of the same kind closer than this are one. */
	UPROPERTY(Config, EditAnywhere, Category = "Sound cues", meta = (ClampMin = "0.0", Units = "cm"))
	float SameSoundDistance = 400.f;

	/** Closer than this, there is no direction to show. */
	UPROPERTY(Config, EditAnywhere, Category = "Sound cues", meta = (ClampMin = "0.0", Units = "cm"))
	float NoArrowDistance = 150.f;

	UPROPERTY(Config, EditAnywhere, Category = "Sound cues", meta = (ClampMin = "8"))
	int32 FontSize = 16;

	UPROPERTY(Config, EditAnywhere, Category = "Sound cues")
	int32 ZOrder = 42;

	UPROPERTY(Config, EditAnywhere, Category = "Sound cues")
	FLinearColor DangerColor = FLinearColor(1.f, 0.45f, 0.2f);

	UPROPERTY(Config, EditAnywhere, Category = "Sound cues")
	FLinearColor AlertColor = FLinearColor(1.f, 0.85f, 0.4f);

	UPROPERTY(Config, EditAnywhere, Category = "Sound cues")
	FLinearColor AmbientColor = FLinearColor(0.85f, 0.88f, 0.9f);
};

/**
 * What the player chose, kept in GameUserSettings.ini (not in the save: it follows the player, not the
 * game). Change it through UAccessibilitySubsystem, which applies and saves it.
 */
UCLASS(Config = GameUserSettings)
class ACCESSIBILITY_API UAccessibilityPreferences : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(Config)
	EAccessibilityColorVision ColorVision = EAccessibilityColorVision::Normal;

	/** How much the colours are moved apart (0 to 1). */
	UPROPERTY(Config)
	float ColorStrength = 1.f;

	/** 1 = as made, 0 = the camera never shakes. */
	UPROPERTY(Config)
	float CameraShake = 1.f;

	UPROPERTY(Config)
	bool bReduceFlashes = false;

	UPROPERTY(Config)
	ESoundCueMode SoundCues = ESoundCueMode::Off;

	/** 0.7 to 2. */
	UPROPERTY(Config)
	float SoundCueSize = 1.f;

	/** Actions started and stopped with one press each. */
	UPROPERTY(Config)
	TArray<FName> PressOnceActions;
};
