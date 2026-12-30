#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "InputCoreTypes.h"
#include "UObject/SoftObjectPtr.h"
#include "GamepadSettings.generated.h"

class UInputAction;
class UInputMappingContext;
class UTexture2D;

/** What the buttons are called on screen. */
UENUM(BlueprintType)
enum class EGamepadButtonStyle : uint8
{
	/** A, B, X, Y, LB, RT... */
	Xbox,
	/** Cross, circle, L1, R2... */
	PlayStation
};

/** A button for an action, while a mapping context is in use. */
USTRUCT(BlueprintType)
struct GAMEPADSUPPORT_API FGamepadButtonMapping
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gamepad")
	TSoftObjectPtr<UInputMappingContext> Context;

	/** Skipped when it does not exist (yet). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gamepad")
	TSoftObjectPtr<UInputAction> Action;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gamepad")
	FKey Key;

	/** Only while the Held Key of the settings is down. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gamepad")
	bool bWithHeldKey = false;
};

USTRUCT(BlueprintType)
struct GAMEPADSUPPORT_API FGamepadKeyIcon
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gamepad")
	FKey Key;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gamepad")
	TSoftObjectPtr<UTexture2D> Xbox;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gamepad")
	TSoftObjectPtr<UTexture2D> PlayStation;
};

/** A vibration when something happens to the player. */
USTRUCT(BlueprintType)
struct GAMEPADSUPPORT_API FGamepadVibration
{
	GENERATED_BODY()

	/** Tag published on the event bus. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gamepad")
	FName Event;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gamepad", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Strength = 0.4f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gamepad", meta = (ClampMin = "0.0", Units = "s"))
	float Seconds = 0.15f;

	/** The big slow motors rather than the small quick ones. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gamepad")
	bool bHeavy = false;
};

/** What the game gives to the gamepad. What each player chose is in UGamepadPreferences. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Gamepad"))
class GAMEPADSUPPORT_API UGamepadSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Held, it gives the other buttons their second use. Invalid: no second use. */
	UPROPERTY(Config, EditAnywhere, Category = "Buttons")
	FKey HeldKey = EKeys::Gamepad_LeftShoulder;

	/** Added while the game runs, beside each context: the assets are not changed. */
	UPROPERTY(Config, EditAnywhere, Category = "Buttons", meta = (TitleProperty = "Key"))
	TArray<FGamepadButtonMapping> Buttons;

	/** Contexts whose buttons the player may change in a menu. */
	UPROPERTY(Config, EditAnywhere, Category = "Buttons")
	TArray<TSoftObjectPtr<UInputMappingContext>> RebindableContexts;

	/** Look actions moved by a stick only: they turn at a steady speed, whatever the frame rate. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	TArray<TSoftObjectPtr<UInputAction>> LookActions;

	/** Stick fully tilted. */
	UPROPERTY(Config, EditAnywhere, Category = "Look", meta = (ClampMin = "1.0", Units = "deg"))
	float YawPerSecond = 160.f;

	UPROPERTY(Config, EditAnywhere, Category = "Look", meta = (ClampMin = "1.0", Units = "deg"))
	float PitchPerSecond = 110.f;

	/** 1 = straight. Higher = finer near the centre. */
	UPROPERTY(Config, EditAnywhere, Category = "Look", meta = (ClampMin = "1.0", ClampMax = "4.0"))
	float LookCurve = 1.7f;

	/** Degrees the game turns for a look value of 1 (2.5 with the engine's legacy input scales, else 1). */
	UPROPERTY(Config, EditAnywhere, Category = "Look", meta = (ClampMin = "0.01"))
	float DegreesPerUnit = 2.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Names", meta = (TitleProperty = "Key"))
	TArray<FGamepadKeyIcon> Icons;

	UPROPERTY(Config, EditAnywhere, Category = "Vibrations", meta = (TitleProperty = "Event"))
	TArray<FGamepadVibration> Vibrations;

	/** When the player's body takes damage. Event is not used. */
	UPROPERTY(Config, EditAnywhere, Category = "Vibrations")
	FGamepadVibration HurtVibration;

	/** Pixels per second of the pointer on screens made for the mouse, on a screen 1080 pixels high. */
	UPROPERTY(Config, EditAnywhere, Category = "Pointer", meta = (ClampMin = "10.0"))
	float PointerSpeed = 1100.f;

	UPROPERTY(Config, EditAnywhere, Category = "Pointer", meta = (ClampMin = "0.0", ClampMax = "0.9"))
	float PointerDeadZone = 0.2f;

	/** A mouse moved less than this did not move (it lies on a table that shakes). */
	UPROPERTY(Config, EditAnywhere, Category = "Pointer", meta = (ClampMin = "0.0"))
	float MouseWakePixels = 6.f;
};

/** What the player chose, kept in GameUserSettings.ini. Change it through UGamepadSubsystem, which applies and saves it. */
UCLASS(Config = GameUserSettings)
class GAMEPADSUPPORT_API UGamepadPreferences : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(Config)
	EGamepadButtonStyle ButtonStyle = EGamepadButtonStyle::Xbox;

	/** 0 = none, 1 = as made. */
	UPROPERTY(Config)
	float Vibration = 1.f;

	/** Gamepad in hand, running and crouching start and stop with one press each. */
	UPROPERTY(Config)
	bool bPressOnce = true;
};
