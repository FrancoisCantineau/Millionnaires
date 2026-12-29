#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "StoryArchiveSettings.generated.h"

class UStoryArchiveAsset;
class UStoryPageWidget;

/** Project Settings > Game > Story Archive. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Story Archive"))
class STORYARCHIVE_API UStoryArchiveSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** The story of the game. */
	UPROPERTY(Config, EditAnywhere, Category = "Story")
	TSoftObjectPtr<UStoryArchiveAsset> Archive;

	/** Bus events that carry the id of something read (Name): a fragment with this id is found. */
	UPROPERTY(Config, EditAnywhere, Category = "Story")
	TArray<FName> ReadEvents;

	/** Published with what a fragment noticed or a conclusion teaches. None = teaches nothing. */
	UPROPERTY(Config, EditAnywhere, Category = "Story")
	FName KnowledgeEvent = TEXT("Event.Knowledge.Learned");

	/** Widget of the page. Empty = the plain page built in C++. */
	UPROPERTY(Config, EditAnywhere, Category = "Reader")
	TSoftClassPtr<UStoryPageWidget> PageClass;

	/** False = fragments that are noticed or told do not open a page by themselves (they still join the file). */
	UPROPERTY(Config, EditAnywhere, Category = "Reader")
	bool bShowNoticedPages = true;

	/** The page closes when the reader is this far from what they read, or from where a page opened by itself. */
	UPROPERTY(Config, EditAnywhere, Category = "Reader", meta = (ClampMin = "50.0", Units = "cm"))
	float CloseDistance = 260.f;

	UPROPERTY(Config, EditAnywhere, Category = "Reader", meta = (ClampMin = "50.0", Units = "cm"))
	float NoticedCloseDistance = 700.f;

	/** A page that opened by itself stays this long, plus the time to read it. */
	UPROPERTY(Config, EditAnywhere, Category = "Reader", meta = (ClampMin = "0.0", Units = "s"))
	float NoticedSeconds = 4.f;

	/** Letters read per second (a slow reader). */
	UPROPERTY(Config, EditAnywhere, Category = "Reader", meta = (ClampMin = "1.0"))
	float LettersPerSecond = 16.f;

	/** Bus events that put the page away (a terminal used, the player hurt...). */
	UPROPERTY(Config, EditAnywhere, Category = "Reader")
	TArray<FName> CloseEvents;

	UPROPERTY(Config, EditAnywhere, Category = "Reader", meta = (ClampMin = "8"))
	int32 FontSize = 17;

	/** Width of the page, in units of a 1080p screen. */
	UPROPERTY(Config, EditAnywhere, Category = "Reader", meta = (ClampMin = "200.0"))
	float PageWidth = 640.f;

	UPROPERTY(Config, EditAnywhere, Category = "Reader")
	FLinearColor PaperColor = FLinearColor(0.60f, 0.55f, 0.44f, 0.97f);

	UPROPERTY(Config, EditAnywhere, Category = "Reader")
	FLinearColor InkColor = FLinearColor(0.02f, 0.018f, 0.015f, 1.f);

	UPROPERTY(Config, EditAnywhere, Category = "Reader")
	int32 ZOrder = 20;
};
