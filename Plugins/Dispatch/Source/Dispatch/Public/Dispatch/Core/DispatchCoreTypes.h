#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "DispatchCoreTypes.generated.h"

class UDispatchMissionDefinition;
class USoundBase;

/** Where a crew member is. */
UENUM(BlueprintType)
enum class EDispatchAgentStatus : uint8
{
	/** In the ship, can be sent. */
	Available,
	/** Out on a mission. */
	OnMission,
	/** Back but hurt: heals over time before being sent again. */
	Recovering,
	/** Lost out there: no signal. Can be found again (rescue, FPS encounter). */
	Missing,
	Dead,
	/** Known but not in the crew yet (locked in a room, to be hired). */
	NotRecruited,
	/** In the ship, asleep (sent to rest): cannot be sent; stress and fatigue drop faster. */
	Resting
};

/** How a mission ended. */
UENUM(BlueprintType)
enum class EDispatchMissionOutcome : uint8
{
	None,
	/** Objective met, full haul. */
	Success,
	/** Came back with part of it. */
	Partial,
	/** Nothing gained. */
	Failure,
	/** Nobody came back. */
	Wipeout
};

/** Stages an event may happen in (bit mask). */
UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EDispatchStageFlags : uint8
{
	None = 0 UMETA(Hidden),
	Travel = 1 << 0,
	Work = 1 << 1,
	Return = 1 << 2
};
ENUM_CLASS_FLAGS(EDispatchStageFlags);

/** Where a mission goes. Filled when the offer is created (zone service). */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchMissionTarget
{
	GENERATED_BODY()

	/** Zone tag (Zone.Food.Kitchen). Empty for legacy missions placed by Mission Location only. */
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Target", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Target")
	FText ZoneName;

	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Target")
	FGameplayTagContainer ZoneTraits;

	/** Resource the team goes for (Resource.Food), if any. */
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Target", meta = (Categories = "Resource"))
	FGameplayTag Resource;

	/** Units of Resource the zone still had when the offer was made (for the UI: "about 12 rations left"). */
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Target")
	float ResourceAvailable = 0.f;

	/** Distance in the zone plugin's unit (ship: minutes of walking). 0 = use the definition's durations. */
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Target")
	float TravelCost = 0.f;

	/** 0..1, live modifiers included at offer time. */
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Target")
	float Danger01 = 0.f;
};

/** One line of the dispatch log: radio messages, reports, alerts. */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchLogEntry
{
	GENERATED_BODY()

	/** Dispatch time (seconds since the start of the game). */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Log")
	double Time = 0.0;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Log")
	FGuid MissionId;

	/** Speaker, NAME_None for the system. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Log")
	FName AgentId;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Log")
	FText Text;

	/** Dispatch.Log.Radio, Dispatch.Log.Alert, Dispatch.Log.Report... */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Log")
	FGameplayTag Kind;

	/** Optional voice line, played by a bridge (speakers of the control room). */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Log")
	TSoftObjectPtr<USoundBase> Voice;
};

/** Something a team brings back. Either a resource amount or an item asset with a count. */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchHaulEntry
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Haul", meta = (Categories = "Resource"))
	FGameplayTag Resource;

	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Haul")
	float Amount = 0.f;

	/** Any asset a bridge understands (gear definition, inventory item...). */
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Haul")
	TSoftObjectPtr<UObject> Item;

	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Haul")
	int32 Count = 0;

	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Haul", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Condition01 = 1.f;

	bool IsResource() const { return Resource.IsValid() && Amount > 0.f; }
	bool IsItem() const { return !Item.IsNull() && Count > 0; }
};

/** Authoring: a possible reward of a mission definition. */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchRewardEntry
{
	GENERATED_BODY()

	/** Resource granted (leave empty for an item reward). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Reward", meta = (Categories = "Resource"))
	FGameplayTag Resource;

	/** Units, rolled in range. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Reward")
	FVector2D AmountRange = FVector2D(1.f, 1.f);

	/** Take the units from the target zone's stock (a finite world) instead of creating them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Reward")
	bool bTakeFromTargetZone = true;

	/** Item granted (gear definition, inventory item...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Reward")
	TSoftObjectPtr<UObject> Item;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Reward")
	FIntPoint CountRange = FIntPoint(1, 1);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Reward", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Chance01 = 1.f;

	/** Also granted (halved) when the mission is only a partial success. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Reward")
	bool bGrantedOnPartial = true;
};

/** One readable term of a success chance ("Zone danger -12%"). */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchChanceTerm
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Dispatch|Success")
	FText Label;

	/** Signed contribution to the chance (0.12 = +12 %). */
	UPROPERTY(BlueprintReadOnly, Category = "Dispatch|Success")
	float Value01 = 0.f;
};

/** What happened to one crew member during a mission. */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchCasualty
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Report")
	FName AgentId;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Report")
	EDispatchAgentStatus Status = EDispatchAgentStatus::Available;

	/** Health lost during the mission (0..1). */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Report")
	float HealthLost01 = 0.f;
};

/** End-of-mission report (kept in the dispatch history). */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchMissionReport
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Report")
	FGuid MissionId;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Report")
	TSoftObjectPtr<UDispatchMissionDefinition> Definition;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Report")
	FDispatchMissionTarget Target;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Report")
	EDispatchMissionOutcome Outcome = EDispatchMissionOutcome::None;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Report")
	TArray<FName> AgentIds;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Report")
	TArray<FDispatchHaulEntry> Haul;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Report")
	TArray<FDispatchCasualty> Casualties;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Report")
	TArray<FDispatchLogEntry> Log;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Dispatch|Report")
	double FinishedTime = 0.0;
};

/**
 * A line said on the radio. Text can use {Agent}, {Zone}, {Resource}, {Amount}.
 * Voice is optional (played by a bridge through the control room speakers).
 */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchRadioLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Radio", meta = (MultiLine = true))
	FText Text;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Radio")
	TSoftObjectPtr<USoundBase> Voice;
};
