#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "EndingsSettings.generated.h"

class UEndingScriptAsset;
class UEndingWidget;

/** Project Settings > Game > Endings. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Endings"))
class ENDINGS_API UEndingsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** How the game can end. Empty = it never does. */
	UPROPERTY(Config, EditAnywhere, Category = "Endings")
	TSoftObjectPtr<UEndingScriptAsset> Script;

	/** Bus event whose tags the player now knows. Also sent with what a stage teaches. */
	UPROPERTY(Config, EditAnywhere, Category = "Endings")
	FName KnowledgeEvent = TEXT("Event.Knowledge.Learned");

	/** Between a choice and its epilogue: the time to read the answer. */
	UPROPERTY(Config, EditAnywhere, Category = "Endings", meta = (ClampMin = "0.1", Units = "s"))
	float EpilogueDelay = 5.f;

	/** Your own widget. Empty = the built-in one. */
	UPROPERTY(Config, EditAnywhere, Category = "Screen")
	TSoftClassPtr<UEndingWidget> WidgetClass;

	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = "10"))
	int32 FontSize = 22;

	/** Width of the text, in units of a 1080p screen. */
	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = "200.0"))
	float TextWidth = 860.f;

	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = "0.0", Units = "s"))
	float FadeSeconds = 1.2f;

	/** A page cannot be skipped before this long: a key pressed once too often. */
	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = "0.0", Units = "s"))
	float MinPageSeconds = 0.6f;

	/** Above the HUD, the subtitles and the terminals. */
	UPROPERTY(Config, EditAnywhere, Category = "Screen")
	int32 ZOrder = 900;
};
