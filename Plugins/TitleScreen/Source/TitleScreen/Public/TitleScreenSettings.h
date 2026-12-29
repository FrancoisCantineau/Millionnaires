#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "TitleScreenSettings.generated.h"

class UTitleScreenWidget;

/** Project Settings > Game > Title Screen. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Title Screen"))
class TITLESCREEN_API UTitleScreenSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** The game opens on the title screen. Off: straight into the level. */
	UPROPERTY(Config, EditAnywhere, Category = "Title Screen")
	bool bShowOnLaunch = true;

	/** Also when pressing Play in the editor. Console at any time: title.show. */
	UPROPERTY(Config, EditAnywhere, Category = "Title Screen", meta = (EditCondition = "bShowOnLaunch"))
	bool bShowInEditor = false;

	/** Level opened by New game (long package name, /Game/...). Empty: the one behind the screen. */
	UPROPERTY(Config, EditAnywhere, Category = "Title Screen")
	FString NewGameLevel;

	/** Your own widget. Empty = the built-in one. */
	UPROPERTY(Config, EditAnywhere, Category = "Title Screen")
	TSoftClassPtr<UTitleScreenWidget> WidgetClass;

	/** Above the HUD, the subtitles and the terminals. */
	UPROPERTY(Config, EditAnywhere, Category = "Title Screen")
	int32 ZOrder = 1000;
};
