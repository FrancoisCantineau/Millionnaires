#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CrewVoicesRadioSettings.generated.h"

class UDialogueSpeaker;

/** Project Settings > Game > Crew Voices on the Radio. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Crew Voices on the Radio"))
class CREWVOICESDIALOGUEBRIDGE_API UCrewVoicesRadioSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Character id -> name, portrait and colour of the subtitles. Without one: their short name, in the crew colour. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	TMap<FName, TSoftObjectPtr<UDialogueSpeaker>> Speakers;

	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	FLinearColor CrewColor = FLinearColor(0.75f, 0.9f, 0.7f, 1.f);

	/** Radio channel tag, by name. None = no channel. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	FName Channel = TEXT("Comms.Crew");

	/** A line still waiting after this long is dropped, with the rest of its exchange. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices", meta = (ClampMin = "0.0", Units = "s"))
	float MaxWaitSeconds = 12.f;
};
