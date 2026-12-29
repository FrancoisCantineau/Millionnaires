#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "StoryVoicesSettings.generated.h"

class UDialogueSpeaker;

/** How one speaker of the story sounds on the radio. */
USTRUCT()
struct STORYDIALOGUEBRIDGE_API FStoryRadioVoice
{
	GENERATED_BODY()

	/** Name, portrait, colour of the subtitles. */
	UPROPERTY(EditAnywhere, Category = "Voice")
	TSoftObjectPtr<UDialogueSpeaker> Speaker;

	/** Radio channel tag, by name (Comms.ShipAI, Comms.Crew...). None = no channel. */
	UPROPERTY(EditAnywhere, Category = "Voice")
	FName Channel;
};

/** Project Settings > Game > Story Voices: who says the spoken fragments. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Story Voices"))
class STORYDIALOGUEBRIDGE_API UStoryVoicesSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Speaker id (FStorySpokenLine::Speaker) -> how it sounds. A line without speaker has no name. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	TMap<FName, FStoryRadioVoice> Voices;

	/** Higher plays first (0 chatter, 50 mission, 100 alarm). */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	int32 Priority = 25;

	/** A line still waiting after this long is dropped (all the lines of a fragment wait together: count them all). */
	UPROPERTY(Config, EditAnywhere, Category = "Voices", meta = (ClampMin = "0.0", Units = "s"))
	float MaxWaitSeconds = 90.f;
};
