#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CrewVoicesSettings.generated.h"

class UCrewVoiceBook;

/** Project Settings > Game > Crew Voices. Everything about the lines themselves is in the book. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Crew Voices"))
class CREWVOICES_API UCrewVoicesSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Off = nobody reacts to anything, and the other systems keep their own lines. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	bool bEnabled = true;

	/** Who the characters are, what they react to and what they say. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices")
	TSoftObjectPtr<UCrewVoiceBook> Book;

	/** How talkative the crew is: multiplies the chance of every reaction that is not certain. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float Talkativeness = 1.f;

	/** Events published right after a save is loaded are old news: no reaction for this long. */
	UPROPERTY(Config, EditAnywhere, Category = "Voices", meta = (ClampMin = "0.0", Units = "s"))
	float QuietAfterLoadSeconds = 5.f;
};
