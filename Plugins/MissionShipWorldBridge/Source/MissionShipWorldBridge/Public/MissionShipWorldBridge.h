#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "MissionDefinition.h"
#include "MissionRunSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "MissionShipWorldBridge.generated.h"

/**
 * PROJECT GLUE between ShipMission and ShipWorld. Listens to the mission cues and:
 * - Voice: plays it once on the speakers of SpeakerZone (every speaker if empty), through
 *   UMusicBroadcastSubsystem::PlayOneShot (music is ducked meanwhile).
 * - PowerCutZone: triggers an Incident.Power on that zone (lights to emergency, speakers off,
 *   metro held) through UIncidentManager.
 * - PowerRestoreZone: resolves the power incidents of that zone.
 * - Incident -> mission (Project Settings > Game > Missions and Incidents): when an incident starts,
 *   the missions whose LinkedIncidentTag / LinkedZone match it are started (none running) or offered
 *   on the dashboard; when the incident is resolved another way, the offer is withdrawn.
 * - Mission success -> the incidents it is linked to are resolved.
 * Disable this plugin and missions still run, silently, and incidents never offer missions.
 */
UCLASS()
class MISSIONSHIPWORLDBRIDGE_API UMissionShipWorldBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Power cut / restore by hand (Blueprint, debug), same as a cue would do. */
	UFUNCTION(BlueprintCallable, Category = "Mission|Ship")
	void CutPowerInZone(FGameplayTag Zone);

	UFUNCTION(BlueprintCallable, Category = "Mission|Ship")
	void RestorePowerInZone(FGameplayTag Zone);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleMissionCue(UMissionDefinition* Mission, const FMissionCue& Cue);

	UFUNCTION()
	void HandleIncidentTriggered(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentResolved(FShipIncident Incident);

	UFUNCTION()
	void HandleMissionStateChanged(UMissionDefinition* Mission, EMissionRunState NewState);

	static bool MissionFixes(const UMissionDefinition* Mission, const FShipIncident& Incident);
	void OfferOrStartFor(const FShipIncident& Incident);

	/** Incidents already seen (escalations broadcast OnIncidentTriggered again). */
	TSet<FGuid> KnownIncidents;

	UPROPERTY()
	TArray<TObjectPtr<UMissionDefinition>> LoadedIncidentMissions;

	class UGameInstance* GetGameInstance() const;
};
