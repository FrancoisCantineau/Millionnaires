#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "Map/Events/IncidentDefinition.h"
#include "IncidentManager.generated.h"

/** One live problem of the ship. Built by TriggerIncidentFromDefinition, or by hand (TriggerIncident). */
USTRUCT(BlueprintType)
struct SHIPWORLD_API FShipIncident
{
	GENERATED_BODY()

	/** Unique id, set by the manager. */
	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	FGuid IncidentID;

	/** Type of incident: Incident.Power, Incident.Leak, Incident.Fire... */
	UPROPERTY(BlueprintReadWrite, Category = "Incident")
	FGameplayTag IncidentTag;

	/** Zone reached (hierarchical: Zone.Quarter reaches Zone.Quarter.Deck2). Empty = the whole ship. */
	UPROPERTY(BlueprintReadWrite, Category = "Incident")
	FGameplayTag AffectedZone;

	/** Deck reached. -1 = every deck. */
	UPROPERTY(BlueprintReadWrite, Category = "Incident")
	int32 AffectedFloor = -1;

	/** Resolves itself after Duration game seconds. */
	UPROPERTY(BlueprintReadWrite, Category = "Incident")
	bool bHasDuration = false;

	UPROPERTY(BlueprintReadWrite, Category = "Incident")
	float Duration = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	bool bIsResolved = false;

	/** World time at start (kept for older Blueprints; prefer StartGameTime). */
	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	float StartTime = 0.0f;

	/** Systems reached: Incident.AffectsSystem.Light, .Power, .Door, .Transit... */
	UPROPERTY(BlueprintReadWrite, Category = "Incident")
	FGameplayTagContainer AffectedSystems;

	/** Data the incident comes from (title, escalation...). Null for hand-made incidents. */
	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	TObjectPtr<UIncidentDefinition> Definition = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "Incident")
	EShipIncidentSeverity Severity = EShipIncidentSeverity::Minor;

	/** Number of escalation steps already applied. */
	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	int32 EscalationStage = 0;

	/** Ship clock time at start (UGameClockSubsystem). */
	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	double StartGameTime = 0.0;

	/** The incident this one spread from (invalid if it started on its own). */
	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	FGuid SourceIncidentID;

	/** 0 = started on its own, 1 = spread from it, 2 = spread from a spread... */
	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	int32 SpreadDepth = 0;
};

/** What the control room dashboard shows for one incident. */
USTRUCT(BlueprintType)
struct SHIPWORLD_API FShipIncidentDisplay
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	FGuid IncidentID;

	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	FGameplayTag IncidentTag;

	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	FText Title;

	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	FText Description;

	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	FText ResolutionHint;

	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	FGameplayTag Zone;

	/** From Project Settings > Game > Ship World > Zones, else the tag itself. */
	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	FText ZoneName;

	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	EShipIncidentSeverity Severity = EShipIncidentSeverity::Minor;

	/** Game seconds since it started. */
	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	double AgeSeconds = 0.0;

	/** Game seconds before it gets worse, -1 if it will not. */
	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	double SecondsToNextEscalation = -1.0;

	/** True if it spread from another incident. */
	UPROPERTY(BlueprintReadOnly, Category = "Incident")
	bool bIsSpread = false;
};

/** What a save keeps of one incident. */
USTRUCT()
struct SHIPWORLD_API FShipIncidentSaveRecord
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FShipIncident Incident;

	/** The definition by path (an object pointer is not kept across a save). */
	UPROPERTY(SaveGame)
	TSoftObjectPtr<UIncidentDefinition> Definition;

	/** Game seconds since it started, at save time. */
	UPROPERTY(SaveGame)
	double AgeSeconds = 0.0;

	/** Game seconds left before it resolves itself, -1 if it does not. */
	UPROPERTY(SaveGame)
	double RemainingDuration = -1.0;
};

USTRUCT()
struct SHIPWORLD_API FShipIncidentsSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	TArray<FShipIncidentSaveRecord> Incidents;

	/** Problems a level starts with and that already happened (see UIncidentManager::ClaimStartingProblem). */
	UPROPERTY(SaveGame)
	TSet<FName> StartingProblems;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnIncidentTriggered, FShipIncident, Incident);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnIncidentResolved, FShipIncident, Incident);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnIncidentEscalated, FShipIncident, Incident);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnIncidentsRestored);

/**
 * Every live problem of the ship (power cuts, leaks, fires...), for the whole game.
 *
 * - Receivers (lamps, speakers, doors, elevators, metro, alarms) listen to OnIncidentTriggered /
 *   OnIncidentResolved and ask IsSystemAffected for their System, Zone and Floor.
 * - An incident made from a UIncidentDefinition gets worse with the ship clock (UGameClockSubsystem):
 *   severity, more systems, spreading to neighbour zones, announcements. Each step fires
 *   OnIncidentEscalated, then OnIncidentTriggered again so receivers pick up new systems.
 * - Every change is published on the gameplay event bus: Event.Incident.Triggered / Escalated /
 *   Resolved, with the incident tag, the zone, Incident.Severity.* and the affected systems
 *   (Incident.AffectsSystem.*) in AdditionalTags,
 *   Magnitude = severity (0 minor, 1 major, 2 critical), Name = incident id.
 * - Saved by SaveFramework (global record "Incidents"): age, escalation step and remaining duration.
 * - Power has its own helpers (CutPower / RestorePower / IsPowerCut), used by the power panels, the
 *   mission cues and the ship.powercut console command.
 */
UCLASS()
class SHIPWORLD_API UIncidentManager : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Shortcut for C++ callers. Null outside a game. */
	static UIncidentManager* Get(const UObject* WorldContextObject);

	UPROPERTY(BlueprintAssignable, Category = "Incidents")
	FOnIncidentTriggered OnIncidentTriggered;

	UPROPERTY(BlueprintAssignable, Category = "Incidents")
	FOnIncidentResolved OnIncidentResolved;

	/** An incident got worse (severity, systems, spread). Read its new state in the parameter. */
	UPROPERTY(BlueprintAssignable, Category = "Incidents")
	FOnIncidentEscalated OnIncidentEscalated;

	/** A save was loaded: the incident list was replaced. */
	UPROPERTY(BlueprintAssignable, Category = "Incidents")
	FOnIncidentsRestored OnIncidentsRestored;

	// ---- Starting ----

	/** Starts a hand-made incident. Its Definition (if any) drives its escalation. Returns its id. */
	UFUNCTION(BlueprintCallable, Category = "Incidents")
	FGuid TriggerIncident(FShipIncident Incident);

	/** Starts an incident from data in Zone (empty = whole ship) on Floor (-1 = every deck). */
	UFUNCTION(BlueprintCallable, Category = "Incidents")
	FGuid TriggerIncidentFromDefinition(UIncidentDefinition* Definition, FGameplayTag Zone, int32 Floor = -1);

	// ---- Resolving ----

	/** Resolves an incident by id (and what spread from it, if its definition says so). */
	UFUNCTION(BlueprintCallable, Category = "Incidents")
	void ResolveIncident(FGuid IncidentID);

	/** Resolves every incident placed exactly on Zone. */
	UFUNCTION(BlueprintCallable, Category = "Incidents")
	void ResolveAllIncidentsInZone(FGameplayTag Zone);

	/** Resolves the incidents of type IncidentTag (any type if empty) in Zone and, optionally, its sub-zones.
	 *  Returns how many were resolved. */
	UFUNCTION(BlueprintCallable, Category = "Incidents")
	int32 ResolveIncidentsMatching(FGameplayTag IncidentTag, FGameplayTag Zone, bool bIncludeSubZones = true);

	UFUNCTION(BlueprintCallable, Category = "Incidents")
	void ResolveAllIncidents();

	// ---- Changing ----

	/** Applies the next escalation step now (a mission cue, a creature breaking something). False if none left. */
	UFUNCTION(BlueprintCallable, Category = "Incidents")
	bool EscalateIncident(FGuid IncidentID);

	/** Raises or lowers the severity by hand. */
	UFUNCTION(BlueprintCallable, Category = "Incidents")
	void SetIncidentSeverity(FGuid IncidentID, EShipIncidentSeverity NewSeverity);

	// ---- Power helpers ----

	/**
	 * For a problem placed in a level (a power panel that starts cut): true the first time in a game,
	 * false ever after, also after a load or when the player comes back. Id: unique, the actor's path.
	 */
	bool ClaimStartingProblem(FName Id);

	/** Cuts the power of Zone / Floor (lights to emergency, speakers, doors, elevators, metro). Uses
	 *  the Power Cut Definition of Project Settings > Ship World when set. Returns the existing cut's id
	 *  if that exact zone and floor are already cut. */
	UFUNCTION(BlueprintCallable, Category = "Incidents|Power")
	FGuid CutPower(FGameplayTag Zone, int32 Floor = -1);

	/** Ends the electrical faults of Zone (and its sub-zones), any floor if Floor is -1. Returns how many.
	 *  A fire or a growth that cuts the power is not ended: see CanRestorePower. */
	UFUNCTION(BlueprintCallable, Category = "Incidents|Power")
	int32 RestorePower(FGameplayTag Zone, int32 Floor = -1, bool bIncludeSubZones = true);

	/** False while something no breaker can fix (a fire out of control, a swallowed zone) keeps Zone dark. */
	UFUNCTION(BlueprintPure, Category = "Incidents|Power")
	bool CanRestorePower(FGameplayTag Zone, int32 Floor = -1) const;

	/** True while a cut reaches a powered device placed in Zone on Floor. */
	UFUNCTION(BlueprintPure, Category = "Incidents|Power")
	bool IsPowerCut(FGameplayTag Zone, int32 Floor = -1) const;

	// ---- Reading ----

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Incidents")
	TArray<FShipIncident> GetActiveIncidents() const;

	/** Incidents placed exactly on Zone. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Incidents")
	TArray<FShipIncident> GetActiveIncidentsInZone(FGameplayTag Zone) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Incidents")
	TArray<FShipIncident> GetActiveIncidentsOnFloor(int32 FloorIndex) const;

	/** An incident of IncidentTag placed exactly on Zone. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Incidents")
	bool HasActiveIncident(FGameplayTag IncidentTag, FGameplayTag Zone) const;

	UFUNCTION(BlueprintPure, Category = "Incidents")
	bool GetIncident(FGuid IncidentID, FShipIncident& OutIncident) const;

	/** Highest severity of the incidents reaching Zone / Floor. False (and Minor) if none does. */
	UFUNCTION(BlueprintPure, Category = "Incidents")
	bool GetHighestSeverity(FGameplayTag Zone, int32 Floor, EShipIncidentSeverity& OutSeverity) const;

	/** Every active incident as the dashboard shows it, worst first, then oldest first. */
	UFUNCTION(BlueprintPure, Category = "Incidents|Dashboard")
	TArray<FShipIncidentDisplay> GetDashboardEntries() const;

	UFUNCTION(BlueprintPure, Category = "Incidents|Dashboard")
	FShipIncidentDisplay MakeDisplay(const FShipIncident& Incident) const;

	/** Display name of a zone (Project Settings > Game > Ship World > Zones), else the tag. */
	UFUNCTION(BlueprintPure, Category = "Incidents|Dashboard")
	static FText GetZoneDisplayName(FGameplayTag Zone);

	/**
	 * True if Incident reaches a receiver (lamp, speaker, door...) of the given System, placed in
	 * Zone on Floor. Zones are hierarchical: an incident on Zone.Quarter reaches a receiver in
	 * Zone.Quarter.Deck2. An incident without zone is ship-wide. Floor -1 (on either side) = any.
	 * An invalid System matches every incident.
	 */
	UFUNCTION(BlueprintPure, Category = "Incidents")
	static bool DoesIncidentAffect(const FShipIncident& Incident, FGameplayTag System, FGameplayTag Zone, int32 Floor = -1);

	/** True while at least one active incident reaches this receiver (see DoesIncidentAffect). */
	UFUNCTION(BlueprintPure, Category = "Incidents")
	bool IsSystemAffected(FGameplayTag System, FGameplayTag Zone, int32 Floor = -1) const;

	/**
	 * True while a save is being loaded: the current incidents are resolved and the saved ones
	 * triggered again, so that lamps and doors follow. Nothing was repaired and nothing new broke:
	 * a listener with a one-time effect (damage, reward, log line) must ignore these calls and
	 * catch up in OnIncidentsRestored.
	 */
	UFUNCTION(BlueprintPure, Category = "Incidents")
	bool IsRestoring() const { return bRestoring; }

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	FShipIncident* FindIncident(const FGuid& IncidentID);
	const FShipIncident* FindIncident(const FGuid& IncidentID) const;

	/** Adds the incident, schedules its timers, announces and broadcasts it. */
	FGuid AddIncident(FShipIncident Incident, bool bAnnounce);

	void ScheduleTimers(const FShipIncident& Incident, double RemainingDuration);
	void ClearTimers(const FGuid& IncidentID);
	void ScheduleNextEscalation(const FShipIncident& Incident);
	void ApplyEscalationStage(const FGuid& IncidentID, int32 StageIndex);
	void SpreadIncident(const FShipIncident& Source, const FGameplayTag& TargetZone);

	double Now() const;
	double GetAge(const FShipIncident& Incident) const;

	void Announce(USoundBase* Sound, const FGameplayTag& Zone) const;
	void Publish(const FGameplayTag& EventTag, const FShipIncident& Incident) const;
	/** Tells the bus which incidents are running, for systems that know them only by the bus. */
	void PublishActiveIncidents() const;

	UFUNCTION()
	void HandleClockRebased(double Delta);

	TArray<FShipIncident> ActiveIncidents;

	/** Ship clock handles per incident (auto resolve, next escalation). */
	TMap<FGuid, int32> DurationHandles;
	TMap<FGuid, int32> EscalationHandles;

	FDelegateHandle QueryHandle;

	TSet<FName> StartingProblems;

	bool bRestoring = false;
};
