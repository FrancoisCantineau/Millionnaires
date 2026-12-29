#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ShortcutVoicesSettings.generated.h"

class UDialogueSpeaker;

/** How one speaker of the shortcut lines sounds on the radio. */
USTRUCT()
struct SHORTCUTSDIALOGUEBRIDGE_API FShortcutRadioVoice
{
	GENERATED_BODY()

	/** Name, portrait, colour of the subtitles. */
	UPROPERTY(EditAnywhere, Category = "Voice")
	TSoftObjectPtr<UDialogueSpeaker> Speaker;

	/** Radio channel tag, by name (Comms.ShipAI, Comms.Crew...). None = no channel. */
	UPROPERTY(EditAnywhere, Category = "Voice")
	FName Channel;
};

/** Project Settings > Game > Shortcut Voices: who says the lines of the opened shortcuts. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Shortcut Voices"))
class SHORTCUTSDIALOGUEBRIDGE_API UShortcutVoicesSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Speaker id (FShortcutDef::Speaker) -> how it sounds. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	TMap<FName, FShortcutRadioVoice> Voices;

	/** Higher plays first (0 chatter, 50 mission, 100 alarm). */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	int32 Priority = 30;

	/** A line still waiting after this long is dropped. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices", meta = (ClampMin = "0.0", Units = "s"))
	float MaxWaitSeconds = 20.f;
};
