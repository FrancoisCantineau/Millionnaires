#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MissionShipWorldBridgeSettings.generated.h"

class UMissionDefinition;

/** Project Settings > Game > Missions and Incidents. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Missions and Incidents"))
class MISSIONSHIPWORLDBRIDGE_API UMissionShipWorldBridgeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UMissionShipWorldBridgeSettings();

	/** Missions that fix ship incidents (their Linked Incident Tag / Linked Zone say which). When such
	 *  an incident starts, its mission is started (if none runs and bStartWhenIdle) or offered. */
	UPROPERTY(Config, EditAnywhere, Category = "Missions")
	TArray<TSoftObjectPtr<UMissionDefinition>> IncidentMissions;

	/** Start the mission at once when no other one runs. False = always wait on the dashboard. */
	UPROPERTY(Config, EditAnywhere, Category = "Missions")
	bool bStartWhenIdle = true;

	/** Succeeding the mission resolves the incidents it is linked to (tag + zone, sub-zones included). */
	UPROPERTY(Config, EditAnywhere, Category = "Missions")
	bool bSuccessResolvesIncident = true;

	/** Leave out the missions whose objectives are not in the level (no Mission Objective component with
	 *  their tag): they could never be finished. They come back as soon as the objectives are there. */
	UPROPERTY(Config, EditAnywhere, Category = "Missions")
	bool bOnlyPlacedMissions = true;
};
