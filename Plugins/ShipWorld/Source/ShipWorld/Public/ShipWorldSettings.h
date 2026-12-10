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

	/** Save the game (slot ShipSave_0) automatically when one of AutosaveOnEvents is published. */
	UPROPERTY(Config, EditAnywhere, Category = "Save")
	bool bAutosave = true;

	/** Event bus tags that trigger an autosave (mission succeeded, shortcut unlocked...). */
	UPROPERTY(Config, EditAnywhere, Category = "Save", meta = (EditCondition = "bAutosave"))
	FGameplayTagContainer AutosaveOnEvents;

	/** Real seconds between two autosaves at least. */
	UPROPERTY(Config, EditAnywhere, Category = "Save", meta = (EditCondition = "bAutosave", ClampMin = "0.0"))
	float AutosaveMinIntervalSeconds = 60.f;

	/** The zone entry of Zone, or of its closest listed parent. Null if none. */
	const FShipZoneInfo* FindZone(const FGameplayTag& Zone) const;
};
