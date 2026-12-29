#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "MissionCampaignSubsystem.h"
#include "MissionCampaignShipWorldBridge.generated.h"

/** Project Settings > Game > Mission Campaign and Incidents. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Mission Campaign and Incidents"))
class MISSIONCAMPAIGNSHIPWORLDBRIDGE_API UMissionCampaignIncidentSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** No random incident while the campaign has at least this many problems open. 0 = never held. */
	UPROPERTY(Config, EditAnywhere, Category = "Pace", meta = (ClampMin = "0"))
	int32 HoldRandomIncidentsAt = 2;
};

/**
 * PROJECT GLUE between MissionCampaign and ShipWorld: the effects that start and end incidents (see
 * CampaignEffect_Incident.h), and random incidents that wait while the campaign keeps the player busy.
 * Disable this plugin: the campaign offers its missions without any incident on the ship.
 */
UCLASS()
class MISSIONCAMPAIGNSHIPWORLDBRIDGE_API UMissionCampaignShipWorldBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleNodeChanged(FName NodeId, ECampaignNodeState NewState);
};
