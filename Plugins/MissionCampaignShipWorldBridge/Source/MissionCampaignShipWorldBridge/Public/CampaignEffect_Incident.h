#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MissionCampaignDefinition.h"
#include "CampaignEffect_Incident.generated.h"

class UIncidentDefinition;

/** Starts an incident in a zone. Nothing if the same kind of incident is already there. */
UCLASS(meta = (DisplayName = "Start Incident"))
class MISSIONCAMPAIGNSHIPWORLDBRIDGE_API UCampaignEffect_StartIncident : public UCampaignEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident")
	TSoftObjectPtr<UIncidentDefinition> Incident;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	virtual void Apply(UWorld& InWorld) const override;
};

/** Ends the incidents of a kind in a zone (sub-zones included). For a lost problem: what burned has burned. */
UCLASS(meta = (DisplayName = "End Incidents"))
class MISSIONCAMPAIGNSHIPWORLDBRIDGE_API UCampaignEffect_EndIncidents : public UCampaignEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident", meta = (Categories = "Incident"))
	FGameplayTag IncidentTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Incident", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	virtual void Apply(UWorld& InWorld) const override;
};
