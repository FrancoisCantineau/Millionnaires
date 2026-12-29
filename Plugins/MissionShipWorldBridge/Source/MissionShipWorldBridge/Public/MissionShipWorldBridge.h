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
 * - Incident -> mission (Project Settings > Game > Missions and Incidents): while an incident lasts,
 *   the missions whose LinkedIncidentTag / LinkedZone / LinkedSystem match it are on the dashboard, or started at
 *   once when none runs (bStartWhenIdle). A mission failed or dropped goes back on the dashboard as
 *   long as its problem lasts. When the incident is resolved another way (a Dispatch team, a power
 *   panel), the offer is withdrawn and a running mission ends (UMissionDefinition::bEndsWithIncident).
 * - Mission success -> the incidents it is linked to are resolved (as soon as the objectives are done
 *   with UMissionDefinition::bObjectivesEndIncident).
 * - A mission whose objectives are not in the level is not offered (bOnlyPlacedMissions).
 *
 * All of this is decided once per frame at most, after the incidents settled: loading a save
 * (which clears and re-adds every incident) or a chain of incidents changes nothing by itself.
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

	/** Asks for one Reconcile next frame. */
	void RequestReconcile();
	/** Puts the dashboard in line with the incidents that are active now. */
	void Reconcile();

	/** Missions whose incident is active (as of the last Reconcile). */
	UPROPERTY()
	TSet<TObjectPtr<UMissionDefinition>> NeededMissions;

	/** Needed missions that already ran and ended: offered again, never started by themselves. */
	UPROPERTY()
	TSet<TObjectPtr<UMissionDefinition>> EndedMissions;

	/** Needed missions that succeeded without resolving their incident: not offered again for it. */
	UPROPERTY()
	TSet<TObjectPtr<UMissionDefinition>> DoneMissions;

	/** Missions already reported as not placed in the level (one warning each). */
	TSet<TWeakObjectPtr<const UMissionDefinition>> ReportedMissing;

	FDelegateHandle PlacedHandle;

	void ResolveLinkedIncidents(const UMissionDefinition* Mission) const;

	bool bReconcileRequested = false;

	UPROPERTY()
	TArray<TObjectPtr<UMissionDefinition>> LoadedIncidentMissions;

	class UGameInstance* GetGameInstance() const;
};
