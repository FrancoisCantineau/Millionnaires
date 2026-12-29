#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "MetroIncidentBridge.generated.h"

class UIncidentDefinition;
class UMetroNetworkSubsystem;

/**
 * PROJECT GLUE between the metro NETWORK and the ship's incidents (both live on the game instance):
 *  - a station loses power when an incident cutting power (Incident.AffectsSystem.Power) reaches
 *    its zone: it goes dark and trains run through it; it lights up again when the cut ends;
 *  - a track is cut while an incident affecting transit (Incident.AffectsSystem.Transit) reaches
 *    its zone: trains wait at the station before it;
 *  - incidents listed in DamagingIncidents (hull breach, fire...) damage the tracks of their zone:
 *    those stay closed after the incident, until repaired;
 *  - a broken train and a damaged track become ship incidents (BreakdownIncidentTag,
 *    TrackDamageIncidentTag) on the control room dashboard, on the maps, and as Dispatch repair
 *    offers (DispatchShipWorldBridge RepairRules); resolving that incident (a repair team came
 *    back) repairs the train / the track, and repairing it on site resolves the incident.
 * Tuning in DefaultGame.ini, section [/Script/MetroShipWorldBridge.MetroIncidentBridge].
 */
UCLASS(Config = Game)
class METROSHIPWORLDBRIDGE_API UMetroIncidentBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Incident types that damage the tracks of their zone (child tags too). */
	UPROPERTY(Config)
	TArray<FGameplayTag> DamagingIncidents;

	/** Incident raised for a broken train. */
	UPROPERTY(Config)
	FGameplayTag BreakdownIncidentTag;

	/** Incident raised for a damaged track. */
	UPROPERTY(Config)
	FGameplayTag TrackDamageIncidentTag;

	/** Optional definitions (title, description, escalation) for those incidents. Their affected
	 *  systems must NOT include transit, or the line would hold itself. */
	UPROPERTY(Config)
	TSoftObjectPtr<UIncidentDefinition> BreakdownDefinition;

	UPROPERTY(Config)
	TSoftObjectPtr<UIncidentDefinition> TrackDamageDefinition;

	/** Zone of the incident when the track has none. */
	UPROPERTY(Config)
	FGameplayTag FallbackZone;

	/** Severity of the incidents raised here (repair offers start at the rule's MinSeverity). */
	UPROPERTY(Config)
	EShipIncidentSeverity Severity = EShipIncidentSeverity::Major;

private:
	UFUNCTION()
	void HandleIncidentTriggered(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentResolved(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentsRestored();

	UFUNCTION()
	void HandleNetworkChanged();

	/** Power of every station and transit cuts of every track, from the active incidents. */
	void RefreshPowerAndCuts();

	/** The incidents go away and come back because a save is being loaded: nothing broke or was repaired. */
	bool IsLoadingSave() const;

	/** One incident per broken train / damaged track, no more, no less. */
	void SyncIncidents();

	void RaiseIncident(FName Key, const FGameplayTag& Tag, const TSoftObjectPtr<UIncidentDefinition>& Definition, const FGameplayTag& Zone);

	FGameplayTag ZoneOfSegment(FName SegmentId) const;

	TWeakObjectPtr<UIncidentManager> BoundIncidents;
	TWeakObjectPtr<UMetroNetworkSubsystem> BoundMetro;

	/** "Train.<id>" / "Track.<id>" -> the incident raised for it. */
	TMap<FName, FGuid> RaisedIncidents;

	/** Re-entrance guard: our own incidents and repairs call us back. */
	bool bSyncing = false;
};
