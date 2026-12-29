#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MissionCampaignSettings.generated.h"

class UMissionCampaignDefinition;

/** Project Settings > Game > Mission Campaign. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Mission Campaign"))
class MISSIONCAMPAIGN_API UMissionCampaignSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Started when a level begins. Empty = none (campaign.start, or StartCampaign). */
	UPROPERTY(Config, EditAnywhere, Category = "Campaign")
	TSoftObjectPtr<UMissionCampaignDefinition> DefaultCampaign;

	/** Levels where the default campaign starts by itself (short names). Empty = all of them. */
	UPROPERTY(Config, EditAnywhere, Category = "Campaign")
	TArray<FString> Maps;

	/** Only open missions whose objectives are in the level. So a campaign can be written whole, and its
	 *  missions join in one by one as their repair points are placed. */
	UPROPERTY(Config, EditAnywhere, Category = "Campaign")
	bool bOnlyPlacedMissions = true;

	/** Without a bridge that brings the mission of an incident: start it at once when no other runs. */
	UPROPERTY(Config, EditAnywhere, Category = "Campaign")
	bool bStartWhenIdle = true;
};
