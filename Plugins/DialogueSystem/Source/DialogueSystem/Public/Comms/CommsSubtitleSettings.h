#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CommsSubtitleSettings.generated.h"

class UCommsSubtitleWidget;

/** Project Settings > Game > Radio Subtitles. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Radio Subtitles"))
class DIALOGUESYSTEM_API UCommsSubtitleSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Off = the game draws its own subtitles (from UCommsSubsystem::OnMessageStarted). */
	UPROPERTY(Config, EditAnywhere, Category = "Subtitles")
	bool bShowSubtitles = true;

	/** Your own widget. Empty = the built-in one. */
	UPROPERTY(Config, EditAnywhere, Category = "Subtitles")
	TSoftClassPtr<UCommsSubtitleWidget> WidgetClass;

	/** Lines on screen at once (the radio and an intercom call can overlap). The oldest goes first. */
	UPROPERTY(Config, EditAnywhere, Category = "Subtitles", meta = (ClampMin = "1", ClampMax = "6"))
	int32 MaxLines = 3;

	UPROPERTY(Config, EditAnywhere, Category = "Subtitles", meta = (ClampMin = "8", ClampMax = "72"))
	int32 FontSize = 20;

	/** Distance to the bottom of the screen (1080p units). */
	UPROPERTY(Config, EditAnywhere, Category = "Subtitles", meta = (ClampMin = "0.0"))
	float BottomMargin = 90.f;

	/** Distance to the left and right edges (1080p units): long lines wrap in between. */
	UPROPERTY(Config, EditAnywhere, Category = "Subtitles", meta = (ClampMin = "0.0"))
	float SideMargin = 420.f;

	UPROPERTY(Config, EditAnywhere, Category = "Subtitles")
	int32 ZOrder = 50;
};

/** What the player chose, kept in GameUserSettings.ini. After a change: UCommsSubtitleSubsystem::ApplyPreferences. */
UCLASS(Config = GameUserSettings)
class DIALOGUESYSTEM_API UCommsSubtitlePreferences : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(Config)
	bool bShow = true;

	/** Size of the texts (0.5 to 3). */
	UPROPERTY(Config)
	float Scale = 1.f;

	/** Black plate behind the texts, 0 = none. */
	UPROPERTY(Config)
	float BackgroundOpacity = 0.f;
};
