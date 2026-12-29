#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PacingTypes.h"
#include "PacingSettings.generated.h"

/** An event of the bus that weighs on the player without having asked. */
USTRUCT(BlueprintType)
struct PACINGDIRECTOR_API FPacingEventRule
{
	GENERATED_BODY()

	/** Tag, by name: unknown = the plugin that sends it is not there. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing")
	FName Event;

	/** Counts as one of these. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing")
	FName Kind;

	/** Only this close to the player (cm). 0 = anywhere. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing", meta = (ClampMin = "0.0", Units = "cm"))
	float MaxDistance = 0.f;
};

/** Project Settings > Game > Pacing Director. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Pacing Director"))
class PACINGDIRECTOR_API UPacingSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPacingSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Off: everything strikes when it wants. */
	UPROPERTY(Config, EditAnywhere, Category = "Pacing")
	bool bEnabled = true;

	/** Off in these maps (test rooms, where things must happen when asked). pacing.on 1 turns it on by hand. */
	UPROPERTY(Config, EditAnywhere, Category = "Pacing")
	TArray<FString> IgnoredMaps;

	UPROPERTY(Config, EditAnywhere, Category = "Pacing")
	FPacingTuning Tuning;

	/** Kinds not listed here are never held back. */
	UPROPERTY(Config, EditAnywhere, Category = "Pacing", meta = (TitleProperty = "Kind"))
	TArray<FPacingKindRule> Kinds;

	UPROPERTY(Config, EditAnywhere, Category = "Events", meta = (TitleProperty = "Event"))
	TArray<FPacingEventRule> Events;

	/** The player got something done: a short calm. */
	UPROPERTY(Config, EditAnywhere, Category = "Events")
	TArray<FName> ReliefEvents;

	/** The player went down: a long calm, whatever was going on. */
	UPROPERTY(Config, EditAnywhere, Category = "Events")
	TArray<FName> SetbackEvents;
};
