#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MissionCampaignDefinition.h"
#include "CampaignEffect_Zone.generated.h"

/** Takes a share of a stock, or adds units to it. */
UCLASS(meta = (DisplayName = "Change Zone Stock"))
class MISSIONCAMPAIGNZONEBRIDGE_API UCampaignEffect_ZoneStock : public UCampaignEffect
{
	GENERATED_BODY()

public:
	/** Sub-zones included when something is taken. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stock", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	/** Child resources included when something is taken (Resource.Food takes the fresh and the canned). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stock", meta = (Categories = "Resource"))
	FGameplayTag Resource;

	/** Share of what is left that is gone for good (0.6 = six units out of ten). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stock", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LostShare = 0.f;

	/** Units that come back, within the zone's maximum. Needs the exact resource of the zone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stock", meta = (ClampMin = "0.0"))
	float AddedUnits = 0.f;

	virtual void Apply(UWorld& InWorld) const override;
};

/** Makes a zone more (or less) dangerous for a few days, or puts it on the map. */
UCLASS(meta = (DisplayName = "Change Zone Danger"))
class MISSIONCAMPAIGNZONEBRIDGE_API UCampaignEffect_ZoneDanger : public UCampaignEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	/** Added to the danger of the zone (0..1). It fades day after day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float DangerDelta = 0.f;

	/** The zone is known from now on: the crew can be sent there. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	bool bMakeKnown = false;

	virtual void Apply(UWorld& InWorld) const override;
};
