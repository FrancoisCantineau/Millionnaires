#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "InputCoreTypes.h"
#include "PauseMenuSettings.generated.h"

class UInputAction;
class UInputMappingContext;
class UPauseMenuWidget;
class USoundClass;

/** One volume slider. */
USTRUCT()
struct PAUSEMENU_API FPauseMenuVolume
{
	GENERATED_BODY()

	/** Its label is the game text PauseMenu.Volume.<Id>. */
	UPROPERTY(EditAnywhere, Category = "Sound")
	FName Id;

	/** Sound classes it turns down, with their children. None can be loaded: no slider. */
	UPROPERTY(EditAnywhere, Category = "Sound")
	TArray<TSoftObjectPtr<USoundClass>> Classes;
};

/** One language of the options. */
USTRUCT()
struct PAUSEMENU_API FPauseMenuLanguage
{
	GENERATED_BODY()

	/** "fr", "en"... */
	UPROPERTY(EditAnywhere, Category = "Language")
	FString Culture;

	/** Written in that language. */
	UPROPERTY(EditAnywhere, Category = "Language")
	FText Name;

	/** The Game Texts of the project are in this language. Off: the English texts of the plugins are used instead. */
	UPROPERTY(EditAnywhere, Category = "Language")
	bool bUseGameTexts = true;
};

/** Project Settings > Game > Pause Menu: what the game decides. What the player decides is in UPauseMenuPreferences. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Pause Menu"))
class PAUSEMENU_API UPauseMenuSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPauseMenuSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Keys that open the menu. They cannot be given to an action. */
	UPROPERTY(Config, EditAnywhere, Category = "Menu")
	TArray<FKey> PauseKeys;

	/** Also in the editor only, where Escape ends the Play session. */
	UPROPERTY(Config, EditAnywhere, Category = "Menu")
	TArray<FKey> EditorPauseKeys;

	/** Your own widget. Empty = the built-in one. */
	UPROPERTY(Config, EditAnywhere, Category = "Menu")
	TSoftClassPtr<UPauseMenuWidget> WidgetClass;

	/** Above the HUD, the subtitles and the terminals. Under a title screen. */
	UPROPERTY(Config, EditAnywhere, Category = "Menu")
	int32 ZOrder = 900;

	// ---- Controls ----

	/** Actions the mouse looks around with: sensitivity and inversion of the mouse. */
	UPROPERTY(Config, EditAnywhere, Category = "Controls")
	TArray<TSoftObjectPtr<UInputAction>> MouseLookActions;

	/** Actions the gamepad stick looks around with. */
	UPROPERTY(Config, EditAnywhere, Category = "Controls")
	TArray<TSoftObjectPtr<UInputAction>> StickLookActions;

	/** The keys of these contexts can be changed by the player. Sticks and mouse moves are left out. */
	UPROPERTY(Config, EditAnywhere, Category = "Controls")
	TArray<TSoftObjectPtr<UInputMappingContext>> RebindableContexts;

	// ---- View ----

	UPROPERTY(Config, EditAnywhere, Category = "View", meta = (ClampMin = "40", ClampMax = "150"))
	float MinFieldOfView = 70.f;

	UPROPERTY(Config, EditAnywhere, Category = "View", meta = (ClampMin = "40", ClampMax = "150"))
	float MaxFieldOfView = 110.f;

	/** Seconds to accept a new window or resolution before the old one comes back. */
	UPROPERTY(Config, EditAnywhere, Category = "View", meta = (ClampMin = "5"))
	float KeepVideoSeconds = 15.f;

	// ---- Sound, language ----

	UPROPERTY(Config, EditAnywhere, Category = "Sound")
	TArray<FPauseMenuVolume> Volumes;

	/** The first one is used until the player chooses. Fewer than two: no language option. */
	UPROPERTY(Config, EditAnywhere, Category = "Language")
	TArray<FPauseMenuLanguage> Languages;
};

/** A key changed by the player. */
USTRUCT()
struct PAUSEMENU_API FPauseMenuKeyChange
{
	GENERATED_BODY()

	/** Action and original key: see UPauseMenuKeys. */
	UPROPERTY()
	FString Row;

	UPROPERTY()
	FKey Key;
};

/**
 * What the player chose, kept in GameUserSettings.ini (not in the save: it follows the player, not the
 * game). Change it through UPauseMenuOptions, which applies it. Window and quality are the engine's own
 * UGameUserSettings, in the same file.
 */
UCLASS(Config = GameUserSettings)
class PAUSEMENU_API UPauseMenuPreferences : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(Config)
	float MouseSensitivity = 1.f;

	UPROPERTY(Config)
	float StickSensitivity = 1.f;

	UPROPERTY(Config)
	bool bInvertMouse = false;

	UPROPERTY(Config)
	bool bInvertStick = false;

	/** Degrees. 0 = the camera of the character as it was made. */
	UPROPERTY(Config)
	float FieldOfView = 0.f;

	/** Display gamma. */
	UPROPERTY(Config)
	float Brightness = 2.2f;

	UPROPERTY(Config)
	float MasterVolume = 1.f;

	/** By FPauseMenuVolume id. Not listed = 1. */
	UPROPERTY(Config)
	TMap<FName, float> Volumes;

	/** Culture. Empty = the language of the system if the game has it, else the first language of the settings. */
	UPROPERTY(Config)
	FString Language;

	UPROPERTY(Config)
	TArray<FPauseMenuKeyChange> Keys;
};
