#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Dispatch/Core/DispatchCrewTypes.h"
#include "DispatchSettings.generated.h"

class UDispatchMissionDefinition;
class UDispatchAgentProfile;
class UDispatchRadioLines;

/**
 * Project Settings > Game > Dispatch. Every balancing number of the Dispatch simulation.
 * Per-mission numbers live in the mission assets; per-agent numbers in the profiles.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Dispatch"))
class DISPATCH_API UDispatchSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UDispatchSettings();

	// ---------- Content ----------

	/** Missions the ship can offer, even when no Dispatch controller is in the level. */
	UPROPERTY(Config, EditAnywhere, Category = "Content")
	TArray<TSoftObjectPtr<UDispatchMissionDefinition>> MissionDefinitions;

	/** Crew members known at start (pawns with a Dispatch Agent component also register themselves). */
	UPROPERTY(Config, EditAnywhere, Category = "Content")
	TArray<TSoftObjectPtr<UDispatchAgentProfile>> StartingCrew;

	UPROPERTY(Config, EditAnywhere, Category = "Content")
	TSoftObjectPtr<UDispatchRadioLines> RadioLines;

	/** Control room stock at the start of a new game (Resource.Food = 6...). */
	UPROPERTY(Config, EditAnywhere, Category = "Content")
	TMap<FGameplayTag, float> StartingStockpile;

	/** Gear in the control room armory at the start of a new game. */
	UPROPERTY(Config, EditAnywhere, Category = "Content")
	TArray<FDispatchStockpileItem> StartingArmory;

	// ---------- Time ----------

	/** Length of a day in dispatch seconds (same as the game clock). */
	UPROPERTY(Config, EditAnywhere, Category = "Time", meta = (ClampMin = "60.0"))
	float SecondsPerDay = 1800.f;

	/** Seconds of travel per unit of zone travel cost (ship: per minute of walking). */
	UPROPERTY(Config, EditAnywhere, Category = "Time", meta = (ClampMin = "0.1"))
	float SecondsPerTravelCostUnit = 6.f;

	/** Random spread of travel times (0.15 = +/-15 %). */
	UPROPERTY(Config, EditAnywhere, Category = "Time", meta = (ClampMin = "0.0", ClampMax = "0.9"))
	float TravelTimeJitter01 = 0.15f;

	/** A team whose weakest member is at 0 health walks back this much slower (wounded carried). */
	UPROPERTY(Config, EditAnywhere, Category = "Time", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float WoundedReturnSlowdown01 = 0.5f;

	// ---------- Offers ----------

	UPROPERTY(Config, EditAnywhere, Category = "Offers")
	bool bAutoSpawnOffers = true;

	UPROPERTY(Config, EditAnywhere, Category = "Offers")
	FVector2D OfferIntervalRangeSec = FVector2D(30.f, 60.f);

	/** No new automatic offer while this many are open. Script-only missions (repairs, purges) don't count. */
	UPROPERTY(Config, EditAnywhere, Category = "Offers", meta = (ClampMin = "1", ClampMax = "16"))
	int32 MaxOpenOffers = 4;

	/** Offers bringing a resource the ship lacks (below its LowSupplyDays) weigh this much more. */
	UPROPERTY(Config, EditAnywhere, Category = "Offers", meta = (ClampMin = "1.0"))
	float NeedOfferWeightMultiplier = 4.f;

	// ---------- Success ----------

	/** Above the success chance but within this band: partial success instead of failure. */
	UPROPERTY(Config, EditAnywhere, Category = "Success", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PartialSuccessBand01 = 0.2f;

	/** Haul multiplier of a partial success. */
	UPROPERTY(Config, EditAnywhere, Category = "Success", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PartialHaulMultiplier = 0.5f;

	/** Success penalty = average stress x this. */
	UPROPERTY(Config, EditAnywhere, Category = "Success", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StressPenaltyWeight = 0.2f;

	UPROPERTY(Config, EditAnywhere, Category = "Success", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FatiguePenaltyWeight = 0.1f;

	/** Success penalty = average missing health x this. */
	UPROPERTY(Config, EditAnywhere, Category = "Success", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WoundPenaltyWeight = 0.3f;

	/** Success penalty = zone danger x this. */
	UPROPERTY(Config, EditAnywhere, Category = "Success", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ZoneDangerPenaltyWeight = 0.3f;

	/** Bonus per agent beyond the first. */
	UPROPERTY(Config, EditAnywhere, Category = "Success", meta = (ClampMin = "0.0", ClampMax = "0.2"))
	float TeamSizeBonusPerExtraAgent = 0.03f;

	// ---------- Crew ----------

	/** Chance that an agent taken down is missing (can be found) rather than dead. */
	UPROPERTY(Config, EditAnywhere, Category = "Crew", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MissingInsteadOfDeathChance01 = 0.6f;

	/** Back with less health than this: the agent must recover before going out again. */
	UPROPERTY(Config, EditAnywhere, Category = "Crew", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RecoveryHealthThreshold01 = 0.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Crew", meta = (ClampMin = "0.0"))
	float HealthRegenPerDay = 0.35f;

	/** Medical supplies used by recovering agents: regen x MedicalRegenMultiplier, MedicalUnitsPerHealth units per 1.0 health. */
	UPROPERTY(Config, EditAnywhere, Category = "Crew", meta = (Categories = "Resource"))
	FGameplayTag MedicalResource;

	UPROPERTY(Config, EditAnywhere, Category = "Crew", meta = (ClampMin = "1.0"))
	float MedicalRegenMultiplier = 3.f;

	UPROPERTY(Config, EditAnywhere, Category = "Crew", meta = (ClampMin = "0.0"))
	float MedicalUnitsPerHealth = 4.f;

	UPROPERTY(Config, EditAnywhere, Category = "Crew", meta = (ClampMin = "0.0"))
	float StressDecayPerDay = 0.25f;

	UPROPERTY(Config, EditAnywhere, Category = "Crew", meta = (ClampMin = "0.0"))
	float FatigueDecayPerDay = 1.f;

	/** Above this stress an agent refuses to go out. */
	UPROPERTY(Config, EditAnywhere, Category = "Crew", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RefuseMissionStress01 = 0.85f;

	/** Below this health an agent cannot go out. */
	UPROPERTY(Config, EditAnywhere, Category = "Crew", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinHealthToGo01 = 0.25f;

	/** Stress the whole crew takes when someone is lost. */
	UPROPERTY(Config, EditAnywhere, Category = "Crew", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StressOnCrewLoss01 = 0.15f;

	// ---------- Morale (stress) ----------

	/** Resting agents lose stress this many times faster. */
	UPROPERTY(Config, EditAnywhere, Category = "Morale", meta = (ClampMin = "1.0"))
	float RestStressDecayMultiplier = 3.f;

	UPROPERTY(Config, EditAnywhere, Category = "Morale", meta = (ClampMin = "1.0"))
	float RestFatigueDecayMultiplier = 3.f;

	/** Hours of sleep when RestAgent is asked for 0. */
	UPROPERTY(Config, EditAnywhere, Category = "Morale", meta = (ClampMin = "0.5"))
	float DefaultRestHours = 8.f;

	/** From this stress, an agent may panic on arriving and on leaving the zone (radio, success down, team stressed). */
	UPROPERTY(Config, EditAnywhere, Category = "Morale", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PanicStress01 = 0.7f;

	/** Chance per check at PanicStress01, rising to twice that at full stress. */
	UPROPERTY(Config, EditAnywhere, Category = "Morale", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PanicChance01 = 0.3f;

	UPROPERTY(Config, EditAnywhere, Category = "Morale", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PanicSuccessPenalty01 = 0.08f;

	/** Stress the rest of the team takes when one panics. */
	UPROPERTY(Config, EditAnywhere, Category = "Morale", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PanicStressToTeam01 = 0.05f;

	/** From this stress, a panicking agent may run off on arrival and hide in the zone (Missing: can be found again). */
	UPROPERTY(Config, EditAnywhere, Category = "Morale", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FleeStress01 = 0.92f;

	UPROPERTY(Config, EditAnywhere, Category = "Morale", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FleeChance01 = 0.35f;

	/** Stress the whole crew loses when a missing member comes back. */
	UPROPERTY(Config, EditAnywhere, Category = "Morale", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StressReliefOnCrewFound01 = 0.15f;

	/**
	 * Bus events (by name, from any plugin) that change the stress of every crew member in the
	 * ship: positive = worse. Defaults: a lost crewmate taken (CrewRescue) +0.12, a rescued
	 * crewmate arriving -0.1.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Morale")
	TMap<FName, float> CrewStressOnEvents;

	/** Experience per skill point gained (profile rating + XP / this, capped at 10). */
	UPROPERTY(Config, EditAnywhere, Category = "Crew", meta = (ClampMin = "0.1"))
	float SkillXPPerPoint = 6.f;

	/** What the crew eats and drinks every day. Empty = Resource.Food, 1 per agent per day. */
	UPROPERTY(Config, EditAnywhere, Category = "Crew")
	TArray<FDispatchUpkeepRule> UpkeepRules;

	// ---------- Misc ----------

	/**
	 * When the game clock jumps forward (hours lost waking up in the infirmary, a crew member lost in
	 * FPS), the Dispatch lives the same time: teams walk on, wounds heal, food is eaten.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Misc")
	bool bFollowGameClockJumps = true;

	/** Also publish Event.Dispatch.* on the gameplay event bus (quests, orchestrator, ambiance). */
	UPROPERTY(Config, EditAnywhere, Category = "Misc")
	bool bPublishGameplayEvents = true;

	/**
	 * Gameplay events (bus) that hire a crew member: the event Payload must be the
	 * UDispatchAgentProfile. Default: Event.Crew.Arrived (CrewRescue plugin, the rescued crewmate
	 * reached the control room). Names, not tags, so the Dispatch does not need that plugin.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Misc")
	TArray<FName> RecruitEventTags = { TEXT("Event.Crew.Arrived") };

	UPROPERTY(Config, EditAnywhere, Category = "Misc", meta = (ClampMin = "10"))
	int32 MaxLogEntries = 200;

	UPROPERTY(Config, EditAnywhere, Category = "Misc", meta = (ClampMin = "1"))
	int32 MaxReports = 30;
};
