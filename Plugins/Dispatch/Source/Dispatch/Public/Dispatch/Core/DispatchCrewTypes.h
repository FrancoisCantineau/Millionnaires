#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"
#include "DispatchCrewTypes.generated.h"

class UDispatchAgentProfile;

/**
 * One piece of gear carried by a crew member (weapon, armour, toolkit...).
 * Item is any asset a loadout service understands: a UDispatchGearDefinition out of the box,
 * an inventory item with a gear fragment through the inventory bridge.
 */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchLoadoutEntry
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Gear")
	TSoftObjectPtr<UObject> Item;

	/** 1 = new, 0 = broken (a broken piece gives nothing and is lost on return). */
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Gear", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Condition01 = 1.f;

	bool IsUsable() const { return !Item.IsNull() && Condition01 > 0.f; }
};

/** A stored item of the control room stockpile (gear waiting to be handed out, loot brought back). */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchStockpileItem
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Stockpile")
	TSoftObjectPtr<UObject> Item;

	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Stockpile", meta = (ClampMin = "1"))
	int32 Count = 1;

	/** Condition of these units (items of different conditions are kept on separate lines). */
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Stockpile", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Condition01 = 1.f;
};

/** Live state of a crew member. The profile asset is static; everything that changes is here. */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchAgentState
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Dispatch|Crew")
	FName AgentId;

	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Dispatch|Crew")
	TSoftObjectPtr<UDispatchAgentProfile> Profile;

	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Dispatch|Crew")
	EDispatchAgentStatus Status = EDispatchAgentStatus::Available;

	/** 0 = down. */
	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Dispatch|Crew")
	float Health01 = 1.f;

	/** Fear and exhaustion of the mind. High stress lowers the success chance; at the top the agent refuses to go out. */
	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Dispatch|Crew")
	float Stress01 = 0.f;

	/** Physical tiredness: goes up with each mission, down with rest. */
	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Dispatch|Crew")
	float Fatigue01 = 0.f;

	/** Lasting conditions (Dispatch.Condition.Wounded.Leg, Dispatch.Condition.Shaken...). */
	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Dispatch|Crew")
	FGameplayTagContainer Conditions;

	/** Experience per skill: every SkillXPPerPoint (settings) adds a point to the profile rating, up to 10. */
	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Dispatch|Crew")
	TMap<EDispatchMissionSkill, float> SkillXP;

	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Dispatch|Crew")
	TArray<FDispatchLoadoutEntry> Loadout;

	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Dispatch|Crew")
	FGuid CurrentMissionId;

	/** Where the agent was lost (Missing / Dead), for rescues and FPS encounters. */
	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Dispatch|Crew", meta = (Categories = "Zone"))
	FGameplayTag LastKnownZone;

	/** Resting: Dispatch time (elapsed seconds) the agent wakes up at. */
	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Dispatch|Crew")
	double RestUntilSeconds = 0.0;

	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Dispatch|Crew")
	int32 MissionsSucceeded = 0;

	UPROPERTY(SaveGame, VisibleAnywhere, BlueprintReadOnly, Category = "Dispatch|Crew")
	int32 MissionsFailed = 0;

	bool IsInShip() const { return Status == EDispatchAgentStatus::Available || Status == EDispatchAgentStatus::Recovering || Status == EDispatchAgentStatus::Resting; }
	bool IsAlive() const { return Status != EDispatchAgentStatus::Dead; }
	bool IsInCrew() const { return Status != EDispatchAgentStatus::Dead && Status != EDispatchAgentStatus::NotRecruited && Status != EDispatchAgentStatus::Missing; }
};

/** What the crew consumes every day from the stockpile, and what happens when it runs out. */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchUpkeepRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Upkeep", meta = (Categories = "Resource"))
	FGameplayTag Resource;

	/** Units per crew member (in the crew, alive) per day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Upkeep", meta = (ClampMin = "0.0"))
	float PerAgentPerDay = 1.f;

	/** Health lost per day by each crew member when nothing is left (scaled by the missing fraction). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Upkeep", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HealthLossPerDayIfShort = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Upkeep", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StressGainPerDayIfShort = 0.2f;

	/** Below this many days of supply the ship asks for this resource (offers weighted up, alert). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Upkeep", meta = (ClampMin = "0.0"))
	float LowSupplyDays = 2.f;
};

/** Everything the Dispatch saves. Self-contained: ids and soft paths only. */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchMissionSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame) FGuid MissionId;
	UPROPERTY(SaveGame) FGuid SourceOfferId;
	UPROPERTY(SaveGame) TSoftObjectPtr<UDispatchMissionDefinition> Definition;
	UPROPERTY(SaveGame) EDispatchMissionMode Mode = EDispatchMissionMode::Dispatch;
	UPROPERTY(SaveGame) EDispatchMissionLocation Location = EDispatchMissionLocation::Any;
	UPROPERTY(SaveGame) FDispatchMissionTarget Target;
	UPROPERTY(SaveGame) FDispatchMissionDifficulty Difficulty;
	UPROPERTY(SaveGame) FVector WorldLocation = FVector::ZeroVector;
	UPROPERTY(SaveGame) float SuccessChance01 = 0.f;
	UPROPERTY(SaveGame) float SuccessModifier01 = 0.f;
	UPROPERTY(SaveGame) TArray<FName> AgentIds;
	UPROPERTY(SaveGame) TArray<FName> ActiveAgentIds;
	UPROPERTY(SaveGame) EDispatchMissionState State = EDispatchMissionState::None;
	UPROPERTY(SaveGame) EDispatchMissionOutcome Outcome = EDispatchMissionOutcome::None;
	UPROPERTY(SaveGame) float StageTime = 0.f;
	UPROPERTY(SaveGame) float StageDuration = 1.f;
	UPROPERTY(SaveGame) int32 Seed = 0;
	UPROPERTY(SaveGame) TArray<FDispatchHaulEntry> Haul;
	UPROPERTY(SaveGame) TArray<FDispatchLogEntry> Log;
	UPROPERTY(SaveGame) TArray<FDispatchCasualty> Casualties;
	UPROPERTY(SaveGame) TArray<FName> FiredEventIds;
	UPROPERTY(SaveGame) double StartTime = 0.0;
	UPROPERTY(SaveGame) bool bRecalled = false;
};

/** An offer still on the board. */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchOfferSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame) FGuid OfferId;
	UPROPERTY(SaveGame) TSoftObjectPtr<UDispatchMissionDefinition> Definition;
	UPROPERTY(SaveGame) EDispatchMissionMode Mode = EDispatchMissionMode::Dispatch;
	UPROPERTY(SaveGame) EDispatchMissionLocation Location = EDispatchMissionLocation::Any;
	UPROPERTY(SaveGame) FDispatchMissionTarget Target;
	UPROPERTY(SaveGame) FDispatchMissionDifficulty Difficulty;
	UPROPERTY(SaveGame) FVector WorldLocation = FVector::ZeroVector;
	UPROPERTY(SaveGame) int32 DayCreated = 1;
	UPROPERTY(SaveGame) int32 Seed = 0;
	UPROPERTY(SaveGame) float TimeLimitSec = 0.f;
	UPROPERTY(SaveGame) float TimeRemainingSec = 0.f;
	UPROPERTY(SaveGame) bool bRequestedByPlayer = false;
};

USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame) double ElapsedSeconds = 0.0;
	UPROPERTY(SaveGame) int32 Day = 1;
	UPROPERTY(SaveGame) TArray<FDispatchAgentState> Crew;
	UPROPERTY(SaveGame) TMap<FGameplayTag, float> StockpileResources;
	UPROPERTY(SaveGame) TArray<FDispatchStockpileItem> StockpileItems;
	UPROPERTY(SaveGame) TArray<FDispatchOfferSaveData> Offers;
	UPROPERTY(SaveGame) TArray<FDispatchMissionSaveData> Missions;
	UPROPERTY(SaveGame) TArray<FDispatchMissionReport> Reports;
	UPROPERTY(SaveGame) TArray<FDispatchLogEntry> Log;
	UPROPERTY(SaveGame) int32 OfferCounter = 0;
	/** Non-repeatable missions already done. */
	UPROPERTY(SaveGame) TArray<TSoftObjectPtr<UDispatchMissionDefinition>> CompletedOnce;
};
