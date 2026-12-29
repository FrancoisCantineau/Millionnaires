#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "Core/ISaveable.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "Dispatch/Core/DispatchCrewTypes.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"
#include "DispatchSubsystem.generated.h"

class UDispatchMissionDefinition;
class UDispatchAgentProfile;
class UDispatchZoneService;
class UDispatchLoadoutService;
class UDispatchPlayerService;
class UDispatchCrewService;
class UDispatchRadioLines;
class UDispatchMissionEvent;
class APawn;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDispatchOfferEvent, const FGuid&, OfferId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDispatchOfferAcceptedEvent, const FGuid&, OfferId, const FGuid&, MissionId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDispatchMissionStateEvent, const FGuid&, MissionId, EDispatchMissionState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDispatchMissionProgressEvent, const FGuid&, MissionId, float, Progress01);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDispatchMissionReportEvent, const FDispatchMissionReport&, Report);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDispatchAgentEvent, FName, AgentId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDispatchLogEvent, const FDispatchLogEntry&, Entry);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDispatchStockpileEvent, FGameplayTag, Resource, float, NewAmount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDispatchStockpileItemsEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FDispatchUpkeepEvent, FGameplayTag, Resource, float, FullNeed, float, Got);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDispatchDayEvent, int32, NewDay);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDispatchPausedEvent, bool, bPaused);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDispatchRestoredEvent);

/** A radio line about to be said, for another plugin to word (UDispatchSubsystem::OnWordLine). */
struct DISPATCH_API FDispatchLineRequest
{
	/** Which list of UDispatchRadioLines ("Departure"). */
	FName List;
	/** Who says it. */
	FName AgentId;
	/** Who it is about, when it is not the speaker (someone lost). */
	FName SubjectId;
	FGameplayTag Zone;
	FText ZoneName;
	FGameplayTag Resource;
	FText ResourceName;
	float Amount = 0.f;

	/** Out: the line, without the speaker's name. */
	FText Text;
	TSoftObjectPtr<USoundBase> Voice;
};
DECLARE_DELEGATE_RetVal_OneParam(bool, FDispatchWordLine, FDispatchLineRequest& /*Request*/);

/**
 * The Dispatch itself: the crew, the control room stockpile, the offers and the missions running
 * out there. Lives for the whole game (game instance), keeps running while the player is away from
 * the control room, and is saved (SaveFramework record "Dispatch").
 *
 * The control room UI (Dispatch Player Controller and its components) is only a view: it reads
 * and orders through this subsystem. Bridges plug the world in through the services
 * (SetZoneService / SetLoadoutService).
 *
 * Mission life: offer -> Accepted -> Traveling -> Working (outcome rolled at the end, haul taken
 * from the zone) -> Returning -> Completed / Failed (haul delivered, report). Events from the
 * mission asset happen during each stage and talk on the radio.
 */
UCLASS()
class DISPATCH_API UDispatchSubsystem : public UGameInstanceSubsystem, public FTickableGameObject, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static UDispatchSubsystem* Get(const UObject* WorldContextObject);

	//~ FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }
	virtual bool IsTickableInEditor() const override { return false; }

	// =========================================================================================
	// Run and time

	/** New game: crew, stockpile, offers and missions back to the settings. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Run")
	void StartNewRun();

	/** Seconds of dispatch time since the start of the game (stops when paused). */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Run")
	double GetElapsedSeconds() const { return ElapsedSeconds; }

	UFUNCTION(BlueprintPure, Category = "Dispatch|Run")
	int32 GetDay() const { return Day; }

	/** Skips time (debug, sleeping): missions, healing and upkeep all advance. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Run")
	void AdvanceTime(float Seconds);

	/** Follow an external day counter (the game clock) instead of SecondsPerDay. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Run")
	void SetDayFromExternalClock(int32 NewDay);

	/** Pause reasons stack (the UI details panel, a cutscene...). */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Run")
	void SetPaused(FName Reason, bool bPaused);

	UFUNCTION(BlueprintPure, Category = "Dispatch|Run")
	bool IsPaused() const { return PauseReasons.Num() > 0; }

	// =========================================================================================
	// Crew

	/** Adds a crew member from a profile (no-op if already known). Returns its id. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Crew")
	FName RegisterAgentProfile(UDispatchAgentProfile* Profile, bool bInCrew = true);

	/** A new crew member joins (lost crewmate hired, survivor found): log, event, pawn appears. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Crew")
	FName RecruitAgent(UDispatchAgentProfile* Profile);

	UFUNCTION(BlueprintPure, Category = "Dispatch|Crew")
	TArray<FDispatchAgentState> GetCrew() const { return Crew; }

	UFUNCTION(BlueprintPure, Category = "Dispatch|Crew")
	bool GetAgentState(FName AgentId, FDispatchAgentState& OutState) const;

	UFUNCTION(BlueprintPure, Category = "Dispatch|Crew")
	UDispatchAgentProfile* GetAgentProfile(FName AgentId) const;

	UFUNCTION(BlueprintPure, Category = "Dispatch|Crew")
	FText GetAgentDisplayName(FName AgentId) const;

	/** True when the agent can be sent now; otherwise OutReason says why (wounded, too scared...). */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Crew")
	bool CanAgentGo(FName AgentId, FText& OutReason) const;

	/** Agents in the crew that can be sent now. */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Crew")
	TArray<FName> GetAvailableAgents() const;

	/** Profile rating + experience + gear, 0..10. */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Crew")
	float GetEffectiveSkill10(FName AgentId, EDispatchMissionSkill Skill, bool bIncludeGear = true) const;

	UFUNCTION(BlueprintCallable, Category = "Dispatch|Crew")
	void HealAgent(FName AgentId, float Amount01);

	UFUNCTION(BlueprintCallable, Category = "Dispatch|Crew")
	void AddAgentStress(FName AgentId, float Amount01);

	/** Missing agent found (rescue, met in FPS): back in the crew, in the ship. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Crew")
	bool ReturnMissingAgent(FName AgentId, float Health01 = 0.3f);

	/** Sends an agent in the ship to sleep for Hours of Dispatch time (0 = settings default): unavailable, recovers faster. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Crew")
	bool RestAgent(FName AgentId, float Hours = 0.f);

	/** Wakes a resting agent up now. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Crew")
	bool WakeAgent(FName AgentId);

	/** Changes the stress of every crew member in the ship (negative = relief). */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Crew")
	void AddCrewStress(float Amount01);

	/** Missing agents, with their last known zone (for rescue missions and FPS encounters). */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Crew")
	TArray<FDispatchAgentState> GetMissingAgents() const;

	/**
	 * Marks a crew member as out in the field outside any Dispatch mission (the player took
	 * control of them in FPS). They count as away (OnMission, body hidden) until released.
	 * bInField false brings them back (Available or Recovering by health). False if impossible.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Crew")
	bool SetAgentInField(FName AgentId, bool bInField);

	/** Link between a crew id and its body in the control room (Dispatch Agent component does it). */
	void RegisterAgentPawn(FName AgentId, APawn* Pawn);
	void UnregisterAgentPawn(FName AgentId, APawn* Pawn);

	UFUNCTION(BlueprintPure, Category = "Dispatch|Crew")
	APawn* GetAgentPawn(FName AgentId) const;

	/** Crew id of a pawn with a Dispatch Agent component (None otherwise). */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Crew")
	static FName GetAgentIdOfPawn(const APawn* Pawn);

	// =========================================================================================
	// Gear

	/** Hands a stockpile item (by index in GetStockpileItems) to an agent. False if slots are full or not gear. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Gear")
	bool EquipAgentFromStockpile(FName AgentId, int32 StockpileItemIndex);

	/** Puts a loadout entry back in the stockpile. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Gear")
	bool UnequipAgent(FName AgentId, int32 LoadoutIndex);

	/** Gear stats of an item (through the loadout service). */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Gear")
	bool GetGearStats(const TSoftObjectPtr<UObject>& Item, FDispatchGearStats& OutStats) const;

	/** Sum of the gear of one agent (condition applied: worn gear gives less). */
	FDispatchGearStats GetAgentGearTotals(FName AgentId) const;

	/** Wears an agent's gear. bWeaponsOnly: only gear with firepower. Wear < 0 = each gear's encounter wear. */
	void WearAgentGear(FName AgentId, float Wear01, bool bWeaponsOnly, FRandomStream& Rng);

	// =========================================================================================
	// Stockpile (control room stores)

	UFUNCTION(BlueprintPure, Category = "Dispatch|Stockpile")
	float GetStockpileAmount(FGameplayTag Resource) const;

	UFUNCTION(BlueprintPure, Category = "Dispatch|Stockpile")
	TMap<FGameplayTag, float> GetStockpile() const { return StockpileResources; }

	UFUNCTION(BlueprintCallable, Category = "Dispatch|Stockpile")
	void AddToStockpile(FGameplayTag Resource, float Amount);

	/** Returns what was really taken. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Stockpile")
	float TakeFromStockpile(FGameplayTag Resource, float Amount);

	/** How many days the crew can live on this resource (upkeep rules). -1 when nobody consumes it. */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Stockpile")
	float GetDaysOfSupply(FGameplayTag Resource) const;

	/**
	 * Portions: what the crew uses of Resource each day is multiplied by Multiplier, for Source (a
	 * rationing system, a mission...). The same Source and Resource replace the old value; 1 removes
	 * it; sources multiply together. Eating less by choice is not a shortage: what it does to people
	 * is up to whoever asked for it (see OnUpkeepApplied). Not saved: sources give it again.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Stockpile")
	void SetUpkeepMultiplier(FName Source, FGameplayTag Resource, float Multiplier);

	UFUNCTION(BlueprintPure, Category = "Dispatch|Stockpile")
	float GetUpkeepMultiplier(FGameplayTag Resource) const;

	UFUNCTION(BlueprintPure, Category = "Dispatch|Stockpile")
	TArray<FDispatchStockpileItem> GetStockpileItems() const { return StockpileItems; }

	UFUNCTION(BlueprintCallable, Category = "Dispatch|Stockpile")
	void AddItemToStockpile(const TSoftObjectPtr<UObject>& Item, int32 Count = 1, float Condition01 = 1.f);

	/** Removes Count units of the line at Index. Returns how many were removed. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Stockpile")
	int32 TakeItemFromStockpile(int32 Index, int32 Count = 1);

	// =========================================================================================
	// Offers

	/** Missions the ship can offer (settings + controllers' lists). */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Offers")
	void AddMissionDefinitions(const TArray<UDispatchMissionDefinition*>& InDefinitions);

	UFUNCTION(BlueprintPure, Category = "Dispatch|Offers")
	TArray<UDispatchMissionDefinition*> GetMissionDefinitions() const;

	UFUNCTION(BlueprintPure, Category = "Dispatch|Offers")
	TArray<FDispatchMissionOffer> GetOffers() const { return Offers; }

	UFUNCTION(BlueprintCallable, Category = "Dispatch|Offers")
	bool TryGetOffer(const FGuid& OfferId, FDispatchMissionOffer& OutOffer) const;

	/** Makes an offer from a definition right now (ignores weights). Invalid guid if no target. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Offers")
	FGuid CreateOffer(UDispatchMissionDefinition* Definition, bool bRequestedByPlayer = false);

	/**
	 * Same as CreateOffer, aimed at Zone instead of the definition's own targetZone: a repair where
	 * the problem is, a rescue where the call came from. The zone service still describes the zone
	 * (name, danger, travel). Invalid guid if the zone already has an offer or a team out.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Offers")
	FGuid CreateOfferInZone(UDispatchMissionDefinition* Definition, FGameplayTag Zone, bool bRequestedByPlayer = false);

	/**
	 * "We need food": makes an offer for the best requestable mission bringing Resource back,
	 * sent to the most logical zone that still has some. Invalid guid if impossible (OutReason says why).
	 */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Offers")
	FGuid RequestMissionForResource(FGameplayTag Resource, FText& OutReason);

	/** Some mission can bring Resource back (now or later in the game). */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Offers")
	bool CanRequestResource(FGameplayTag Resource) const;

	/**
	 * Nothing left within reach: offers to scout the nearest place nobody knows yet (a mission of type
	 * Dispatch.Mission.Explore). Returns the one already offered if there is one. Invalid guid if
	 * everything is known or every scout is out (OutReason says why).
	 */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Offers")
	FGuid RequestExploration(FText& OutReason);

	UFUNCTION(BlueprintCallable, Category = "Dispatch|Offers")
	bool DeclineOffer(const FGuid& OfferId);

	/** Presentation data set by the map (site actor, marker position). */
	void SetOfferPresentation(const FGuid& OfferId, class ADispatchMissionSiteActor* Site, const FVector& WorldLocation);

	/** Auto spawning tuning (a controller can override the settings). */
	void SetOfferSpawning(bool bAuto, const FVector2D& IntervalRangeSec);

	// =========================================================================================
	// Missions

	/** True if these agents can take this offer; otherwise OutReason says why. */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Missions")
	bool CanAcceptOffer(const FGuid& OfferId, const TArray<FName>& AgentIds, FText& OutReason) const;

	/** Sends the team. Returns the new mission id (invalid if refused). */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Missions")
	FGuid AcceptOffer(const FGuid& OfferId, const TArray<FName>& AgentIds);

	/** Success chance for a team on a definition and target, with a readable breakdown. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Missions")
	float ComputeSuccessChance(const UDispatchMissionDefinition* Definition, const FDispatchMissionDifficulty& Difficulty, const FDispatchMissionTarget& Target, const TArray<FName>& AgentIds, FDispatchMissionSuccessBreakdown& OutBreakdown) const;

	/** Same, for an offer. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Missions")
	bool ComputeOfferSuccessChance(const FGuid& OfferId, const TArray<FName>& AgentIds, float& OutChance01, FDispatchMissionSuccessBreakdown& OutBreakdown) const;

	/** Radio order: the team comes back now (a mission not yet done fails). */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Missions")
	bool RecallMission(const FGuid& MissionId);

	/** The work was done by someone else (the player): a team not done yet turns around, with a success. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Missions")
	bool FinishWorkEarly(const FGuid& MissionId);

	UFUNCTION(BlueprintPure, Category = "Dispatch|Missions")
	TArray<FDispatchActiveMission> GetActiveMissions() const { return Missions; }

	UFUNCTION(BlueprintCallable, Category = "Dispatch|Missions")
	bool TryGetActiveMission(const FGuid& MissionId, FDispatchActiveMission& OutMission) const;

	UFUNCTION(BlueprintCallable, Category = "Dispatch|Missions")
	bool TryGetActiveMissionFromOffer(const FGuid& SourceOfferId, FDispatchActiveMission& OutMission) const;

	UFUNCTION(BlueprintPure, Category = "Dispatch|Missions")
	bool IsAgentBusy(FName AgentId) const;

	UFUNCTION(BlueprintPure, Category = "Dispatch|Missions")
	TArray<FDispatchMissionReport> GetReports() const { return Reports; }

	UFUNCTION(BlueprintPure, Category = "Dispatch|Missions")
	TArray<FDispatchLogEntry> GetLog() const { return RadioLog; }

	/**
	 * Travel time to Zone (and its sub-zones) and back is multiplied by Multiplier, for Source (a
	 * bridge: "Metro", a shortcut system...). The same Source and Zone replace the old value;
	 * 1 removes it. Between several faster ways (below 1) the team takes the best; slowdowns
	 * (above 1) multiply together. Read when a team sets off or turns home.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Missions")
	void SetTravelTimeMultiplier(FName Source, FGameplayTag Zone, float Multiplier);

	/** Removes every multiplier given by Source. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Missions")
	void ClearTravelTimeMultipliers(FName Source);

	/**
	 * Every mission's success chance changes by Delta01, for Source (hunger, a ship-wide panic...).
	 * Shown under Label in the breakdown. The same Source replaces the old value; 0 removes it.
	 * Not saved: sources give it again.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Missions")
	void SetCrewSuccessModifier(FName Source, float Delta01, const FText& Label);

	/** What applies to Zone now, each source counting for its most specific zone that reaches it (1 = none). */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Missions")
	float GetTravelTimeMultiplier(FGameplayTag Zone) const;

	// ---------- For mission effects (C++) ----------

	FDispatchActiveMission* FindMissionMutable(const FGuid& MissionId);
	/** Hurts an agent on a mission (toughness and armour applied). Takes him down at 0. */
	void DamageAgent(FName AgentId, float Damage01, const FGuid& MissionId, FGameplayTag Condition, bool bCanTakeDown = true);
	/** Takes an agent out of a mission: missing or dead. KnownZone = where, for a loss outside any mission. */
	void LoseAgent(FName AgentId, const FGuid& MissionId, bool bDead, FGameplayTag KnownZone = FGameplayTag());
	void DelayMission(const FGuid& MissionId, float Seconds);
	void AddMissionSuccessModifier(const FGuid& MissionId, float Delta01);
	/** Rolls a reward entry and adds it to a mission's haul. */
	void GrantReward(const FGuid& MissionId, const FDispatchRewardEntry& Reward, float Multiplier, FRandomStream& Rng);
	void AddHaul(const FGuid& MissionId, const FDispatchHaulEntry& Entry);
	/** Turns a team back (mission not done = failure). */
	void TurnBack(const FGuid& MissionId, bool bByRecall);
	/** Writes on the dispatch log (and the mission's log when MissionId is valid). */
	void AddLog(const FGuid& MissionId, FName AgentId, const FText& Text, FGameplayTag Kind, const TSoftObjectPtr<USoundBase>& Voice = nullptr);
	/** Says a random line of Lines ({Agent}, {Zone}, {Resource}, {Amount} replaced). */
	void SayLine(const FGuid& MissionId, FName AgentId, const TArray<FDispatchRadioLine>& Lines, FRandomStream& Rng, FGameplayTag Kind, float Amount = 0.f, FName SubjectAgentId = NAME_None, const FText& ResourceOverride = FText::GetEmpty());
	/** Words the lines of the crew: true = Text and Voice are filled. Unbound or false = UDispatchRadioLines. */
	FDispatchWordLine OnWordLine;
	/** Publishes Event.Dispatch.* on the gameplay event bus (when enabled). Name = AgentId. */
	void PublishGameplayEvent(FGameplayTag EventTag, FName AgentId, FGameplayTag Zone, FGameplayTag Extra = FGameplayTag()) const;

	// =========================================================================================
	// Services

	/** Plugs the world (zones, resources). Null = back to the default (no world knowledge). */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Services")
	void SetZoneService(UDispatchZoneService* Service);

	UFUNCTION(BlueprintCallable, Category = "Dispatch|Services")
	void SetLoadoutService(UDispatchLoadoutService* Service);

	/** Plugs the first person game: the player can take offers in person. Null = back to the default (no). */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Services")
	void SetPlayerService(UDispatchPlayerService* Service);

	UFUNCTION(BlueprintPure, Category = "Dispatch|Services")
	UDispatchPlayerService* GetPlayerService() const { return PlayerService; }

	/** Plugs what makes each crew member different (talents, fears...). Null = back to the default (nothing). */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Services")
	void SetCrewService(UDispatchCrewService* Service);

	UFUNCTION(BlueprintPure, Category = "Dispatch|Services")
	UDispatchCrewService* GetCrewService() const { return CrewService; }

	// =========================================================================================
	// The player

	/** True if the player can do this offer in person now. False without a reason = never. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Player")
	bool CanPlayerTakeOffer(const FGuid& OfferId, FText& OutReason) const;

	UFUNCTION(BlueprintCallable, Category = "Dispatch|Player")
	bool PlayerTakeOffer(const FGuid& OfferId, FText& OutMessage);

	/**
	 * The player hands over what they carry: Item, or every supply when Item is empty (gear is kept
	 * unless named). Returns what moved. Publishes Event.Dispatch.Supply.Deposited per resource.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Player")
	TArray<FDispatchHaulEntry> DepositFromPlayer(AActor* Player, const TSoftObjectPtr<UObject>& Item);

	UFUNCTION(BlueprintPure, Category = "Dispatch|Services")
	UDispatchZoneService* GetZoneService() const { return ZoneService; }

	UFUNCTION(BlueprintPure, Category = "Dispatch|Services")
	UDispatchLoadoutService* GetLoadoutService() const { return LoadoutService; }

	// =========================================================================================
	// Save

	UFUNCTION(BlueprintPure, Category = "Dispatch|Save")
	FDispatchSaveData ExportSaveData() const;

	UFUNCTION(BlueprintCallable, Category = "Dispatch|Save")
	void ImportSaveData(const FDispatchSaveData& Data);

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

	// =========================================================================================
	// Events

	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchOfferEvent OnOfferAdded;

	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchOfferEvent OnOfferRemoved;

	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchOfferEvent OnOfferExpired;

	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchOfferAcceptedEvent OnOfferAccepted;

	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchMissionStateEvent OnMissionStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchMissionProgressEvent OnMissionProgress;

	/** A mission ended (completed or failed): full report. */
	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchMissionReportEvent OnMissionFinished;

	/** Anything about an agent changed (status, health, stress, gear). */
	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchAgentEvent OnAgentChanged;

	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchLogEvent OnLogEntry;

	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchStockpileEvent OnStockpileChanged;

	/** The player gave units of a resource to the control room (not the hauls of the teams). */
	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchStockpileEvent OnPlayerDeposited;

	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchStockpileItemsEvent OnStockpileItemsChanged;

	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchDayEvent OnDayChanged;

	/** Once a day per upkeep rule. FullNeed = what everyone would use without portions, Got = what they had. */
	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchUpkeepEvent OnUpkeepApplied;

	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchPausedEvent OnPausedChanged;

	/** After a load or a new run: views rebuild everything. */
	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Events")
	FDispatchRestoredEvent OnRestored;

private:
	// Simulation
	void Simulate(float DeltaSeconds);
	void TickOffers(float DeltaSeconds);
	void TickMissions(float DeltaSeconds);
	void TickCrew(float DeltaSeconds);
	void OnNewDay(int32 DaysPassed);
	void ApplyUpkeep();
	void CheckLowSupplies();

	void GenerateOffer();
	/** An exploration of a place that is already known. */
	bool IsScoutingKnownPlace(const UDispatchMissionDefinition* Definition) const;
	bool BuildOffer(UDispatchMissionDefinition* Definition, int32 Seed, bool bRequestedByPlayer, FDispatchMissionOffer& OutOffer, FText* OutReason = nullptr);
	TArray<FGameplayTag> GetBusyZones() const;
	float GetOfferWeight(const UDispatchMissionDefinition* Definition) const;
	FDispatchMissionDifficulty RollDifficulty(const UDispatchMissionDefinition* Definition, FRandomStream& Rng) const;
	void ScheduleNextOffer();

	void SetMissionState(FDispatchActiveMission& Mission, EDispatchMissionState NewState);
	float RollStageDuration(const FDispatchActiveMission& Mission, EDispatchMissionState State) const;
	void RollStageEvents(FDispatchActiveMission& Mission, EDispatchStageFlags Stage);
	void FireEvent(const FGuid& MissionId, int32 EventIndex, EDispatchStageFlags Stage);
	void ResolveWork(FDispatchActiveMission& Mission);
	void FinishMission(const FGuid& MissionId);
	void CheckWipeout(const FGuid& MissionId);
	EDispatchStageFlags StageOf(EDispatchMissionState State) const;

	FDispatchAgentState* FindAgent(FName AgentId);
	const FDispatchAgentState* FindAgent(FName AgentId) const;
	void SetAgentStatus(FDispatchAgentState& Agent, EDispatchAgentStatus NewStatus);
	void NotifyAgentChanged(FName AgentId);
	float GetTeamCombatPower(const TArray<FName>& AgentIds) const;
	float GetBestTeamSkill(const TArray<FName>& AgentIds, EDispatchMissionSkill Skill) const;
	FGameplayTagContainer GetTeamTraits(const TArray<FName>& AgentIds) const;
	float GetTeamCarryCapacity(const TArray<FName>& AgentIds) const;
	void GrantExperience(FDispatchAgentState& Agent, const UDispatchMissionDefinition* Definition, EDispatchMissionOutcome Outcome);

	const UDispatchRadioLines* GetRadioLines() const;
	TArray<FDispatchUpkeepRule> GetUpkeepRules() const;
	FText FormatLine(const FText& Pattern, FName AgentId, const FDispatchMissionTarget* Target, float Amount, const FText& ResourceOverride) const;
	static FText ShortTagName(const FGameplayTag& Tag);
	FName EventIdOf(const UDispatchMissionEvent* Event, int32 Index) const;
	void AddOffer(const FDispatchMissionOffer& Offer);
	void CleanupFinishedMissions();
	FRandomStream MakeRng(int32 Salt) const;
	int32 CountCrewInShipOrOut() const;
	void TrimLog();

	void LoadSettingsContent();
	void ListenToRecruitEvents();

	UFUNCTION()
	void HandleGameClockJumped(double SecondsSkipped);
	void ListenToMoraleEvents();
	/** Panic / flight of the most stressed members of a team (on arrival: bCanFlee). */
	void CheckTeamNerve(const FGuid& MissionId, bool bCanFlee);
	void ResetRuntime();

	// State
	UPROPERTY(Transient)
	TArray<TObjectPtr<UDispatchMissionDefinition>> Definitions;

	UPROPERTY(Transient)
	TArray<FDispatchAgentState> Crew;

	UPROPERTY(Transient)
	TArray<FDispatchMissionOffer> Offers;

	UPROPERTY(Transient)
	TArray<FDispatchActiveMission> Missions;

	UPROPERTY(Transient)
	TArray<FDispatchMissionReport> Reports;

	UPROPERTY(Transient)
	TArray<FDispatchLogEntry> RadioLog;

	UPROPERTY(Transient)
	TMap<FGameplayTag, float> StockpileResources;

	UPROPERTY(Transient)
	TArray<FDispatchStockpileItem> StockpileItems;

	UPROPERTY(Transient)
	TArray<TSoftObjectPtr<UDispatchMissionDefinition>> CompletedOnce;

	UPROPERTY(Transient)
	TObjectPtr<UDispatchZoneService> ZoneService;

	UPROPERTY(Transient)
	TObjectPtr<UDispatchLoadoutService> LoadoutService;

	UPROPERTY(Transient)
	TObjectPtr<UDispatchPlayerService> PlayerService;

	UPROPERTY(Transient)
	TObjectPtr<UDispatchCrewService> CrewService;

	UPROPERTY(Transient)
	TObjectPtr<UDispatchRadioLines> RadioLines;

	/** Source -> zone -> travel time multiplier (not saved: sources give them again). */
	TMap<FName, TMap<FGameplayTag, float>> TravelMultipliers;
	/** Source -> resource -> share of the daily use (not saved). */
	TMap<FName, TMap<FGameplayTag, float>> UpkeepMultipliers;
	/** Source -> label and change of every success chance (not saved). */
	TMap<FName, TPair<FText, float>> CrewSuccessModifiers;
	TMap<FName, TWeakObjectPtr<APawn>> AgentPawns;
	TSet<FName> PauseReasons;
	TSet<FGameplayTag> LowSupplyAlerted;

	double ElapsedSeconds = 0.0;
	int32 Day = 1;
	bool bExternalDay = false;
	float TimeUntilNextOffer = 10.f;
	bool bAutoSpawnOffers = true;
	FVector2D OfferIntervalRangeSec = FVector2D(30.f, 60.f);
	int32 OfferCounter = 0;
	int32 RunSeed = 1337;
	bool bInitialized = false;
	/** True while an event's effects run (wipeout is checked once they are all applied). */
	bool bApplyingEffects = false;
	/** True while an agent is lost by running off (the others say the Fled line). */
	bool bLosingByFlight = false;
	float CrewTickAccumulator = 0.f;
};
