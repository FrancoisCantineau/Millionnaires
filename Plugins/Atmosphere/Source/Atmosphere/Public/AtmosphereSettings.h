#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "AtmosphereSettings.generated.h"

class UTensionProfile;
class UAmbienceProfile;

/** Project Settings > Game > Atmosphere. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Atmosphere"))
class ATMOSPHERE_API UAtmosphereSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UAtmosphereSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Tension tuning for every world. Empty = built-in defaults. */
	UPROPERTY(Config, EditAnywhere, Category = "Tension")
	TSoftObjectPtr<UTensionProfile> TensionProfile;

	/** Ambience where no AAmbienceZoneVolume covers the listener. Empty = silence. */
	UPROPERTY(Config, EditAnywhere, Category = "Ambience")
	TSoftObjectPtr<UAmbienceProfile> DefaultAmbience;

	/** Bus events that say a zone lost / got back its power (zone tag in AdditionalTags). */
	UPROPERTY(Config, EditAnywhere, Category = "Ambience")
	FGameplayTag IncidentStartedEvent;

	UPROPERTY(Config, EditAnywhere, Category = "Ambience")
	FGameplayTag IncidentEndedEvent;

	/** Bus events that say what a running incident is like now (same context as the started event).
	 *  Left empty in the ini = Event.Incident.Escalated and Event.Incident.Active (ShipWorld). */
	UPROPERTY(Config, EditAnywhere, Category = "Ambience")
	FGameplayTagContainer IncidentUpdatedEvents;

	/** Broadcast when a level starts, to be told what is already running. Empty = Event.Incident.Query (ShipWorld). */
	UPROPERTY(Config, EditAnywhere, Category = "Ambience")
	FGameplayTag IncidentQueryEvent;

	/** Only incidents carrying one of these tags (in AdditionalTags) make a zone "unpowered".
	 *  Left empty in the ini = Incident.AffectsSystem.Power (ShipWorld). */
	UPROPERTY(Config, EditAnywhere, Category = "Ambience")
	FGameplayTagContainer UnpoweringIncidents;

	/** Root of zone tags (a zone tag in AdditionalTags is recognised by it). */
	UPROPERTY(Config, EditAnywhere, Category = "Ambience")
	FGameplayTag ZoneRootTag;

	/** Master switch (debug: compare with and without). */
	UPROPERTY(Config, EditAnywhere, Category = "Ambience")
	bool bEnableAmbience = true;

	/** Resolves tag fields left empty in the ini with their default names. */
	FGameplayTag GetIncidentStartedEvent() const;
	FGameplayTag GetIncidentEndedEvent() const;
	FGameplayTagContainer GetIncidentUpdatedEvents() const;
	FGameplayTag GetIncidentQueryEvent() const;
	FGameplayTag GetZoneRootTag() const;
	FGameplayTagContainer GetUnpoweringIncidents() const;
};
