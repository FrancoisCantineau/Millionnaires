#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "InputCoreTypes.h"
#include "PlayerHUDTypes.h"
#include "PlayerHUDSettings.generated.h"

class UPlayerHUDWidget;

/** The HUD goes away between two events of the gameplay event bus (a terminal opened, then closed). */
USTRUCT()
struct PLAYERHUD_API FHUDHideBetween
{
	GENERATED_BODY()

	/** Event tag, by name: harmless if the plugin that publishes it is absent. */
	UPROPERTY(EditAnywhere, Category = "HUD")
	FName Start;

	UPROPERTY(EditAnywhere, Category = "HUD")
	FName End;
};

/** Project Settings > Game > Player HUD: what the game decides. What the player decides is in UPlayerHUDPreferences. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Player HUD"))
class PLAYERHUD_API UPlayerHUDSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPlayerHUDSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Off = no HUD at all, whatever the player chose. */
	UPROPERTY(Config, EditAnywhere, Category = "HUD")
	bool bShowHUD = true;

	/** Your own widget. Empty = the built-in one. */
	UPROPERTY(Config, EditAnywhere, Category = "HUD")
	TSoftClassPtr<UPlayerHUDWidget> WidgetClass;

	/** Under the subtitles (50 in DialogueSystem). */
	UPROPERTY(Config, EditAnywhere, Category = "HUD")
	int32 ZOrder = 40;

	/** Default mode per element: a gauge id (Health, Hunger, Flashlight...) or Weapon, Objective,
	 *  Prompt, Notices, Radio, Hurt. Not listed = Auto. */
	UPROPERTY(Config, EditAnywhere, Category = "HUD")
	TMap<FName, EHUDVisibility> ElementModes;

	// ---- When ----

	/** How long an element stays after a change. */
	UPROPERTY(Config, EditAnywhere, Category = "When", meta = (ClampMin = "0.5", Units = "s"))
	float StaySeconds = 5.f;

	/** Press one of these to see everything for a moment. */
	UPROPERTY(Config, EditAnywhere, Category = "When")
	TArray<FKey> CheckKeys;

	UPROPERTY(Config, EditAnywhere, Category = "When", meta = (ClampMin = "0.5", Units = "s"))
	float CheckSeconds = 5.f;

	/** How long everything shows when the player starts in a body. 0 = nothing. */
	UPROPERTY(Config, EditAnywhere, Category = "When", meta = (ClampMin = "0.0", Units = "s"))
	float NewPawnSeconds = 6.f;

	UPROPERTY(Config, EditAnywhere, Category = "When", meta = (ClampMin = "0.0", Units = "s"))
	float FadeInSeconds = 0.15f;

	UPROPERTY(Config, EditAnywhere, Category = "When", meta = (ClampMin = "0.0", Units = "s"))
	float FadeOutSeconds = 0.8f;

	/** Hidden while the mouse cursor is shown (menus, inventory, control room). */
	UPROPERTY(Config, EditAnywhere, Category = "When")
	bool bHideWithCursor = true;

	/** Hidden while the view is not the player's body (a screen, a drone, a cutscene). */
	UPROPERTY(Config, EditAnywhere, Category = "When")
	bool bHideAwayFromBody = true;

	UPROPERTY(Config, EditAnywhere, Category = "When")
	TArray<FHUDHideBetween> HideBetween;

	// ---- Look ----

	UPROPERTY(Config, EditAnywhere, Category = "Look", meta = (ClampMin = "8", ClampMax = "40"))
	int32 FontSize = 13;

	/** Distance to the left and right edges (1080p units). */
	UPROPERTY(Config, EditAnywhere, Category = "Look", meta = (ClampMin = "0.0"))
	float SideMargin = 56.f;

	UPROPERTY(Config, EditAnywhere, Category = "Look", meta = (ClampMin = "0.0"))
	float VerticalMargin = 48.f;

	/** How far under the centre of the screen the prompt is (1080p units). */
	UPROPERTY(Config, EditAnywhere, Category = "Look", meta = (ClampMin = "0.0"))
	float PromptOffset = 130.f;

	UPROPERTY(Config, EditAnywhere, Category = "Look", meta = (ClampMin = "20.0"))
	float BarWidth = 130.f;

	UPROPERTY(Config, EditAnywhere, Category = "Look", meta = (ClampMin = "1.0"))
	float BarHeight = 3.f;

	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FLinearColor TextColor = FLinearColor(0.80f, 0.82f, 0.78f);

	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FLinearColor LowColor = FLinearColor(1.f, 0.55f, 0.16f);

	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FLinearColor CriticalColor = FLinearColor(0.95f, 0.16f, 0.11f);

	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FLinearColor HurtColor = FLinearColor(0.16f, 0.f, 0.f);

	/** Opacity of the screen edges after a very heavy hit. */
	UPROPERTY(Config, EditAnywhere, Category = "Look", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MaxHurtOpacity = 0.7f;
};

/**
 * What the player chose, kept in GameUserSettings.ini (not in the save: it follows the player, not the
 * game). Change it through UPlayerHUDSubsystem, which applies and saves it.
 */
UCLASS(Config = GameUserSettings)
class PLAYERHUD_API UPlayerHUDPreferences : public UObject
{
	GENERATED_BODY()

public:
	/** Off = nothing on screen. */
	UPROPERTY(Config)
	bool bShowHUD = true;

	/** Size of everything (0.7 to 2). */
	UPROPERTY(Config)
	float Scale = 1.f;

	/** 0.2 to 1. */
	UPROPERTY(Config)
	float Opacity = 1.f;

	/** Dark plate behind the texts, easier to read. */
	UPROPERTY(Config)
	bool bTextBackground = false;

	/** "!" or "!!" next to what is low or critical, for players who do not tell the colours apart. */
	UPROPERTY(Config)
	bool bAlertMarks = false;

	/** Wins over the modes of the game. */
	UPROPERTY(Config)
	TMap<FName, EHUDVisibility> ElementModes;
};
