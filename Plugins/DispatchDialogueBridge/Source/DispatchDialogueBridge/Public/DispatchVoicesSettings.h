#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DispatchVoicesSettings.generated.h"

class UDialogueSpeaker;

/** Project Settings > Game > Dispatch Voices: the dispatch log on DialogueSystem's radio. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Dispatch Voices"))
class DISPATCHDIALOGUEBRIDGE_API UDispatchVoicesSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Crew id -> name, portrait and colour of the subtitles. A crew member without one speaks under their own name. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	TMap<FName, TSoftObjectPtr<UDialogueSpeaker>> Speakers;

	/** Who says the lines nobody in particular says (supplies running out, a team lost). Empty = no name. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	TSoftObjectPtr<UDialogueSpeaker> ControlRoomSpeaker;

	/** Subtitle colour of the crew members without a speaker asset. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	FLinearColor CrewColor = FLinearColor(0.75f, 0.9f, 0.7f, 1.f);

	/** Radio channel tag, by name. None = no channel. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	FName Channel = TEXT("Comms.Crew");

	/** Higher plays first (0 chatter, 50 mission, 100 alarm). */
	UPROPERTY(Config, EditAnywhere, Category = "Priority")
	int32 ChatterPriority = 20;

	UPROPERTY(Config, EditAnywhere, Category = "Priority")
	int32 ReportPriority = 40;

	UPROPERTY(Config, EditAnywhere, Category = "Priority")
	int32 AlertPriority = 65;

	/** Chatter closer than this to the last one is left to the dispatch log: a busy crew does not cover the
	 *  player's own mission. Alerts and reports always go through. */
	UPROPERTY(Config, EditAnywhere, Category = "Priority", meta = (ClampMin = "0.0", Units = "s"))
	float ChatterGapSeconds = 12.f;

	/** A line still waiting after this long is dropped. */
	UPROPERTY(Config, EditAnywhere, Category = "Priority", meta = (ClampMin = "0.0", Units = "s"))
	float MaxWaitSeconds = 20.f;
};
