#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Map/Events/IncidentManager.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "DispatchShipWorldBridge.generated.h"

class UDispatchSubsystem;
class UDispatchMissionDefinition;
struct FDispatchActiveMission;

/** "This kind of incident can be fixed by a Dispatch team": one line of the bridge's config. */
USTRUCT()
struct DISPATCHSHIPWORLDBRIDGE_API FDispatchRepairRule
{
	GENERATED_BODY()

	/** Incident type it repairs (child tags too: Incident.Power catches Incident.Power.Cut). */
	UPROPERTY()
	FGameplayTag IncidentTag;

	/** The repair mission, offered in the incident's zone (its targetZone is ignored). */
	UPROPERTY()
	TSoftObjectPtr<UDispatchMissionDefinition> Mission;

	/** Offered only from this severity (an escalation can bring it up later). */
	UPROPERTY()
	EShipIncidentSeverity MinSeverity = EShipIncidentSeverity::Major;
};

/**
 * Ship incidents -> Dispatch (the dashboard and the crew finally talk):
 *  - every new incident is written on the dispatch log (system line);
 *  - each team out in a zone reached by a new incident (or by an escalation) loses some success
 *    chance and gains stress, and says so on the radio;
 *  - incidents listed in RepairRules become repair offers aimed at their zone (once per incident,
 *    as soon as they reach MinSeverity); a successful repair mission resolves the matching
 *    incidents of its zone; an offer whose incident is gone is withdrawn.
 * Lines: game texts DispatchShipWorld.Log.Incident ({Incident}, {Zone}),
 * DispatchShipWorld.Log.Repaired ({Incident}, {Zone}), DispatchShipWorld.Radio.Incident.1, .2...
 * ({Agent}, {Incident}, {Zone}); English defaults.
 * Tuning in DefaultGame.ini, section [/Script/DispatchShipWorldBridge.DispatchShipWorldBridge].
 */
UCLASS(Config = Game)
class DISPATCHSHIPWORLDBRIDGE_API UDispatchShipWorldBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Incidents a team can repair. Empty = incidents only weigh on teams already out. */
	UPROPERTY(Config)
	TArray<FDispatchRepairRule> RepairRules;

	/** Success chance lost by a team out where a Minor incident starts (x2 Major, x3 Critical). */
	UPROPERTY(Config)
	float SuccessPenaltyPerSeverity = 0.05f;

	/** Stress gained by each agent of that team (same scale). */
	UPROPERTY(Config)
	float StressPerSeverity = 0.04f;

	/** Write every new incident on the dispatch log. */
	UPROPERTY(Config)
	bool bLogIncidents = true;

	/** Withdraw a repair offer once nothing is left to repair in its zone. */
	UPROPERTY(Config)
	bool bWithdrawStaleOffers = true;

private:
	UFUNCTION()
	void HandleIncidentTriggered(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentResolved(FShipIncident Incident);

	/** A save was loaded: offers are not saved, so live incidents are offered again. */
	UFUNCTION()
	void HandleIncidentsRestored();

	UFUNCTION()
	void HandleMissionFinished(const FDispatchMissionReport& Report);

	/** Penalty, stress and a radio line for every team out where Incident hits (once per stage). */
	void HitTeamsOut(UDispatchSubsystem& Dispatch, const FShipIncident& Incident);

	/** Offers the repair of Incident if a rule matches and it is not offered yet. */
	void TryOfferRepair(UDispatchSubsystem& Dispatch, const FShipIncident& Incident);

	/** The most specific rule for this incident type, null if none. */
	const FDispatchRepairRule* FindRule(const FGameplayTag& IncidentTag) const;

	/** True if a team is already out, or an offer waits, for Definition in Zone. */
	static bool IsAlreadyHandled(const UDispatchSubsystem& Dispatch, const UDispatchMissionDefinition* Definition, const FGameplayTag& Zone);

	static bool ZonesOverlap(const FShipIncident& Incident, const FGameplayTag& MissionZone);
	static int32 SeverityWeight(EShipIncidentSeverity Severity);
	static FText IncidentName(const FShipIncident& Incident);

	TWeakObjectPtr<UIncidentManager> BoundIncidents;
	TWeakObjectPtr<UDispatchSubsystem> BoundDispatch;

	/** Incident -> escalation stage already applied to teams out (an escalation hits again). */
	TMap<FGuid, int32> HitStages;
	/** Incidents whose repair was already offered. */
	TSet<FGuid> Offered;
};
