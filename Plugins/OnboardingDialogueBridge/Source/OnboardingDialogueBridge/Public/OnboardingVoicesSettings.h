#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "OnboardingVoicesSettings.generated.h"

class UDialogueSpeaker;

/** How one onboarding speaker sounds on the radio. */
USTRUCT()
struct ONBOARDINGDIALOGUEBRIDGE_API FOnboardingRadioVoice
{
	GENERATED_BODY()

	/** Name, portrait, colour of the radio subtitles. */
	UPROPERTY(EditAnywhere, Category = "Voice")
	TSoftObjectPtr<UDialogueSpeaker> Speaker;

	/** Radio channel tag, by name (Comms.ShipAI, Comms.Crew...). None = no channel. */
	UPROPERTY(EditAnywhere, Category = "Voice")
	FName Channel;

	/** Replaces the line's priority when >= 0 (the ship AI may cut chatter). */
	UPROPERTY(EditAnywhere, Category = "Voice")
	int32 Priority = -1;

	/** Cut a lower priority message to talk. */
	UPROPERTY(EditAnywhere, Category = "Voice")
	bool bInterruptLower = false;
};

/** Project Settings > Game > Onboarding Voices: onboarding speakers on DialogueSystem's radio. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Onboarding Voices"))
class ONBOARDINGDIALOGUEBRIDGE_API UOnboardingVoicesSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UOnboardingVoicesSettings();

	/** Speaker id (FOnboardingLine::SpeakerId) -> how it sounds. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	TMap<FName, FOnboardingRadioVoice> Voices;

	/** Lines of unknown speakers go on the radio too (unattributed). Off = they fall back to the plugin's 2D voice. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	bool bRouteUnknownSpeakers = true;

	/** A line still waiting on the radio after this long is dropped (a hint said too late misleads). */
	UPROPERTY(Config, EditAnywhere, Category = "Voices", meta = (ClampMin = "0.0", Units = "s"))
	float MaxWaitSeconds = 12.f;
};
