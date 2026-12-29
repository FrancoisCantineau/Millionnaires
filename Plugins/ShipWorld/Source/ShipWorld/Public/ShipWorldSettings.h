#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "ShipWorldSettings.generated.h"

class UIncidentDefinition;

/** A zone of the ship as the dashboard and the incidents see it. */
USTRUCT(BlueprintType)
struct SHIPWORLD_API FShipZoneInfo
{
	GENERATED_BODY()

	/** Zone.Quarter, Zone.Quarter.Deck2... Sub-zones can be listed too. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	FGameplayTag Zone;

	/** Shown on the dashboard ("Quartiers equipage"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	FText DisplayName;

	/** Zones an incident can spread to (FIncidentEscalationStage::bSpreadToNeighbours). Not mirrored
	 *  automatically: list the link on both zones if it goes both ways. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	FGameplayTagContainer Neighbours;
};

/** A problem that can appear on its own while the ship clock runs. */
USTRUCT(BlueprintType)
struct SHIPWORLD_API FRandomIncidentEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident")
	TSoftObjectPtr<UIncidentDefinition> Definition;

	/** One of these zones is picked at random. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident", meta = (Categories = "Zone"))
	FGameplayTagContainer Zones;

	/** Relative chance against the other entries. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident", meta = (ClampMin = "0.0"))
	float Weight = 1.f;

	/** Not before this ship day (1 = from the start): problems get worse as days pass. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident", meta = (ClampMin = "1"))
	int32 FromDay = 1;
};

/** Project Settings > Game > Ship World. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Ship World"))
class SHIPWORLD_API UShipWorldSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UShipWorldSettings();

	/** Names and neighbours of the ship zones. */
	UPROPERTY(Config, EditAnywhere, Category = "Zones", meta = (TitleProperty = "Zone"))
	TArray<FShipZoneInfo> Zones;

	/** Used by UIncidentManager::CutPower when set, so power cuts can escalate and be announced.
	 *  Empty = a plain power cut (lights, speakers, doors, metro) that never gets worse. */
	UPROPERTY(Config, EditAnywhere, Category = "Incidents")
	TSoftObjectPtr<UIncidentDefinition> PowerCutDefinition;

	/** Publish every incident change on the gameplay event bus (Event.Incident.*). */
	UPROPERTY(Config, EditAnywhere, Category = "Incidents")
	bool bPublishIncidentsOnEventBus = true;

	/** Problems that appear on their own over ship time (UIncidentDirector). Empty = none. */
	UPROPERTY(Config, EditAnywhere, Category = "Incidents|Random", meta = (TitleProperty = "Definition"))
	TArray<FRandomIncidentEntry> RandomIncidents;

	/** Average ship hours between two random problems. */
	UPROPERTY(Config, EditAnywhere, Category = "Incidents|Random", meta = (ClampMin = "0.1"))
	float MeanGameHoursBetweenRandomIncidents = 4.f;

	/** Never two random problems closer than this. */
	UPROPERTY(Config, EditAnywhere, Category = "Incidents|Random", meta = (ClampMin = "0.0"))
	float MinGameHoursBetweenRandomIncidents = 1.f;

	/** No new random problem while this many incidents are active (all kinds). */
	UPROPERTY(Config, EditAnywhere, Category = "Incidents|Random", meta = (ClampMin = "1"))
	int32 MaxActiveIncidentsForRandom = 3;

	/** Save the game (slot ShipSave_0) automatically when one of AutosaveOnEvents is published. */
	UPROPERTY(Config, EditAnywhere, Category = "Save")
	bool bAutosave = true;

	/** Event bus tags that trigger an autosave (mission succeeded, shortcut unlocked...). */
	UPROPERTY(Config, EditAnywhere, Category = "Save", meta = (EditCondition = "bAutosave"))
	FGameplayTagContainer AutosaveOnEvents;

	/** Real seconds between two autosaves at least. */
	UPROPERTY(Config, EditAnywhere, Category = "Save", meta = (EditCondition = "bAutosave", ClampMin = "0.0"))
	float AutosaveMinIntervalSeconds = 60.f;

	/** Real minutes between two saves made without any event (0 = only on events). */
	UPROPERTY(Config, EditAnywhere, Category = "Save", meta = (EditCondition = "bAutosave", ClampMin = "0.0"))
	float AutosaveEveryMinutes = 5.f;

	/** Resume the saved game when the game is launched, as long as no menu asks. Off: every launch is a new game. */
	UPROPERTY(Config, EditAnywhere, Category = "Save")
	bool bContinueOnStart = false;

	/** The zone entry of Zone, or of its closest listed parent. Null if none. */
	const FShipZoneInfo* FindZone(const FGameplayTag& Zone) const;
};
