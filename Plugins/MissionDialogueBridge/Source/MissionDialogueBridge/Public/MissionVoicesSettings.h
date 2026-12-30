#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MissionVoicesSettings.generated.h"

class UDialogueSpeaker;

/** How one mission speaker sounds on the radio. */
USTRUCT()
struct MISSIONDIALOGUEBRIDGE_API FMissionRadioVoice
{
	GENERATED_BODY()

	/** Name, portrait, colour of the subtitles. */
	UPROPERTY(EditAnywhere, Category = "Voice")
	TSoftObjectPtr<UDialogueSpeaker> Speaker;

	/** Radio channel tag, by name (Comms.ShipAI, Comms.Crew...). None = no channel. */
	UPROPERTY(EditAnywhere, Category = "Voice")
	FName Channel;

	/** Higher plays first (0 chatter, 50 mission, 100 alarm). */
	UPROPERTY(EditAnywhere, Category = "Voice")
	int32 Priority = 60;
};

/** Project Settings > Game > Mission Voices: the lines of the mission cues on DialogueSystem's radio. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Mission Voices"))
class MISSIONDIALOGUEBRIDGE_API UMissionVoicesSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Speaker id (FMissionCue::SpeakerId) -> how it sounds. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	TMap<FName, FMissionRadioVoice> Voices;

	/** Play the sound of the cue on the radio too. Off = only the subtitle, because
	 *  MissionShipWorldBridge already plays it on the ship speakers. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	bool bPlayVoiceOnRadio = false;

	/** A line still waiting after this long is dropped. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices", meta = (ClampMin = "0.0", Units = "s"))
	float MaxWaitSeconds = 30.f;
};
