#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/EngineTypes.h"
#include "ZoneResourceSettings.generated.h"

class UZoneDefinition;

/** Project Settings > Game > Zone Resources. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Zone Resources"))
class ZONERESOURCES_API UZoneResourceSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UZoneResourceSettings();

	/** Registers every UZoneDefinition asset of the project at game start (asset registry). */
	UPROPERTY(Config, EditAnywhere, Category = "Zones")
	bool bAutoDiscoverZoneAssets = true;

	/** Only look for zone assets under these paths (e.g. /Game/30-Game_Settings/Data/Zones). Empty = whole project. */
	UPROPERTY(Config, EditAnywhere, Category = "Zones", meta = (ContentDir, EditCondition = "bAutoDiscoverZoneAssets"))
	TArray<FDirectoryPath> DiscoveryPaths;

	/** Zones always registered, discovered or not. */
	UPROPERTY(Config, EditAnywhere, Category = "Zones")
	TArray<TSoftObjectPtr<UZoneDefinition>> ZoneDefinitions;

	/**
	 * Share of an event's danger (AddDangerModifier: creature sighted, ambush, agent lost) that is
	 * forgotten every day. 0 = never. Dangers held by a system (SetDangerModifier) do not fade.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Danger", meta = (ClampMin = "0", ClampMax = "1"))
	float DangerFadePerDay01 = 0.35f;

	/** Logs every stock change (verbose, for balancing). */
	UPROPERTY(Config, EditAnywhere, Category = "Debug")
	bool bLogStockChanges = false;
};
