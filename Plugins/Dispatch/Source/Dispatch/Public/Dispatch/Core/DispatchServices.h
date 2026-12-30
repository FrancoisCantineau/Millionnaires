#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GameplayTagContainer.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "Dispatch/Core/DispatchCrewTypes.h"
#include "Dispatch/Missions/DispatchMissionTypes.h"
#include "Dispatch/Agents/DispatchGearDefinition.h"
#include "DispatchServices.generated.h"

class UDispatchMissionDefinition;
class UDispatchSubsystem;
class UWorld;

/**
 * How the Dispatch sees the world. The default knows nothing (missions go where their definition
 * says, resources are infinite). A bridge replaces it (UDispatchSubsystem::SetZoneService) to
 * plug a real world: the ZoneResources bridge picks the zone that still has food, takes the haul
 * from the zone's finite stock, raises a zone's danger when a team reports a creature...
 * Subclass in C++ or Blueprint.
 */
UCLASS(Blueprintable)
class DISPATCH_API UDispatchZoneService : public UObject
{
	GENERATED_BODY()

public:
	/** Set by the subsystem when installed. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Dispatch|Zones")
	TObjectPtr<UDispatchSubsystem> Dispatch = nullptr;

	/**
	 * Picks where a new offer of Definition goes. BusyZones are already used by another offer or
	 * mission (one mission per place). False = the offer cannot be made now (no zone left with the resource).
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Zones")
	bool ResolveTarget(UDispatchMissionDefinition* Definition, const TArray<FGameplayTag>& BusyZones, int32 Seed, FDispatchMissionTarget& OutTarget);

	/** The team takes up to Wanted units of Resource in the target zone. Returns what they found. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Zones")
	float CollectResource(const FDispatchMissionTarget& Target, FGameplayTag Resource, float Wanted);

	/** A lucky find of something else in the zone (loot chance). False = nothing. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Zones")
	bool CollectBonusFind(const FDispatchMissionTarget& Target, int32 Seed, float Amount, FDispatchHaulEntry& OutHaul);

	/** Live danger of a zone (0..1), for the success chance and events. Default: the target's own value. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Zones")
	float GetZoneDanger(const FDispatchMissionTarget& Target);

	/** A team changed what is known about a zone's danger (creature sighted, zone cleared). */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Zones")
	void ReportZoneDanger(FGameplayTag Zone, FName Source, float Delta);

	/** A team found a place (new zone on the map). */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Zones")
	void DiscoverZone(FGameplayTag Zone);

	/** An agent was lost in a zone (missing or dead). */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Zones")
	void OnAgentLost(FName AgentId, FGameplayTag Zone, EDispatchAgentStatus Status);

	/** A world position for a zone (map marker) when no mission site actor matches. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Zones")
	bool GetZoneWorldLocation(FGameplayTag Zone, FVector& OutLocation);

	/** The zone a world position is in (someone fell there in FPS). None when the world does not know. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Zones")
	FGameplayTag FindZoneAtLocation(FVector Location);

	/** Days passed (regeneration of the world's stocks...). */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Zones")
	void OnDaysPassed(float Days);

	/** The crew already knows this place: no need to scout it. Default: no knowledge, so never known. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Zones")
	bool IsZoneKnown(FGameplayTag Zone);

	virtual bool ResolveTarget_Implementation(UDispatchMissionDefinition* Definition, const TArray<FGameplayTag>& BusyZones, int32 Seed, FDispatchMissionTarget& OutTarget);
	virtual float CollectResource_Implementation(const FDispatchMissionTarget& Target, FGameplayTag Resource, float Wanted);
	virtual bool CollectBonusFind_Implementation(const FDispatchMissionTarget& Target, int32 Seed, float Amount, FDispatchHaulEntry& OutHaul);
	virtual float GetZoneDanger_Implementation(const FDispatchMissionTarget& Target);
	virtual void ReportZoneDanger_Implementation(FGameplayTag Zone, FName Source, float Delta);
	virtual void DiscoverZone_Implementation(FGameplayTag Zone);
	virtual void OnAgentLost_Implementation(FName AgentId, FGameplayTag Zone, EDispatchAgentStatus Status);
	virtual bool GetZoneWorldLocation_Implementation(FGameplayTag Zone, FVector& OutLocation);
	virtual FGameplayTag FindZoneAtLocation_Implementation(FVector Location);
	virtual void OnDaysPassed_Implementation(float Days);
	virtual bool IsZoneKnown_Implementation(FGameplayTag Zone);
};

/**
 * How the Dispatch reads gear. The default understands UDispatchGearDefinition; the inventory
 * bridge also reads inventory items with a gear fragment (a weapon's Dispatch stats).
 */
UCLASS(Blueprintable)
class DISPATCH_API UDispatchLoadoutService : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Dispatch|Gear")
	TObjectPtr<UDispatchSubsystem> Dispatch = nullptr;

	/** Stats of one piece of gear. False when the item is not gear. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Gear")
	bool GetGearStats(const TSoftObjectPtr<UObject>& Item, FDispatchGearStats& OutStats);

	/** A piece of gear broke (condition 0) on an agent. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Gear")
	void OnGearBroken(FName AgentId, const FDispatchLoadoutEntry& Entry);

	// ---- What the player carries (needs an inventory: the default service has none) ----

	/** The player can hand things to the crew and take some back. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Player")
	bool SupportsPlayerItems();

	/** What Player carries that the crew can use. Supplies: Resource and Amount, plus the item they come
	 *  from. Gear: Item and Count only. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Player")
	void GetPlayerItems(AActor* Player, TArray<FDispatchHaulEntry>& OutItems);

	/** Moves every unit of Item from Player to the control room. False = nothing moved. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Player")
	bool DepositPlayerItem(AActor* Player, const TSoftObjectPtr<UObject>& Item, FDispatchHaulEntry& OutDeposited);

	/** The player can carry this piece of the armory (a real weapon, not a Dispatch-only asset). */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Player")
	bool CanPlayerCarry(const TSoftObjectPtr<UObject>& Item);

	/** Hands one unit of the armory line StockpileIndex to Player. False = no room, or not for them. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Player")
	bool GivePlayerItem(AActor* Player, int32 StockpileIndex);

	/** Condition (0 to 1) of one unit of Item put in the armory from a bag. Default: as new. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Player")
	float GetDepositCondition(const TSoftObjectPtr<UObject>& Item);

	virtual float GetDepositCondition_Implementation(const TSoftObjectPtr<UObject>& Item) { return 1.f; }
	virtual bool SupportsPlayerItems_Implementation() { return false; }
	virtual void GetPlayerItems_Implementation(AActor* Player, TArray<FDispatchHaulEntry>& OutItems) {}
	virtual bool DepositPlayerItem_Implementation(AActor* Player, const TSoftObjectPtr<UObject>& Item, FDispatchHaulEntry& OutDeposited) { return false; }
	virtual bool CanPlayerCarry_Implementation(const TSoftObjectPtr<UObject>& Item) { return false; }
	virtual bool GivePlayerItem_Implementation(AActor* Player, int32 StockpileIndex) { return false; }

	virtual bool GetGearStats_Implementation(const TSoftObjectPtr<UObject>& Item, FDispatchGearStats& OutStats);
	virtual void OnGearBroken_Implementation(FName AgentId, const FDispatchLoadoutEntry& Entry);
};

/** One line about what makes a crew member different, for the mission sheet. */
USTRUCT(BlueprintType)
struct DISPATCH_API FDispatchAgentTrait
{
	GENERATED_BODY()

	/** Short: "Claustrophobic". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Crew")
	FText Name;

	/** What it does, in one sentence. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Crew")
	FText Description;

	/** Above 0: a strength. Under 0: a weakness. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Crew")
	int32 Good = 0;

	/** It plays a part in the mission looked at. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Crew")
	bool bCountsHere = false;
};

/**
 * What makes one crew member different from another, beyond the skills of the profile. By default
 * nothing. A bridge replaces it (UDispatchSubsystem::SetCrewService): talents, fears, friendships.
 * The Dispatch asks at the moment each number is needed, so nothing has to be kept up to date.
 */
UCLASS(Blueprintable)
class DISPATCH_API UDispatchCrewService : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Dispatch|Crew")
	TObjectPtr<UDispatchSubsystem> Dispatch = nullptr;

	/** What this team adds to (or takes from) the success chance, one named term per reason. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Crew")
	void GetChanceTerms(const UDispatchMissionDefinition* Definition, const FDispatchMissionTarget& Target, const TArray<FName>& AgentIds, TArray<FDispatchChanceTerm>& OutTerms);

	/** Multiplies how long a stage takes this team (travel, work, return). */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Crew")
	float GetDurationMultiplier(const FDispatchActiveMission& Mission, EDispatchMissionState Stage);

	/** Multiplies the wounds this agent takes now. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Crew")
	float GetDamageMultiplier(FName AgentId);

	/** Multiplies the stress this agent takes now (never the relief). */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Crew")
	float GetStressMultiplier(FName AgentId);

	/** Multiplies what this agent carries back. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Crew")
	float GetCarryMultiplier(FName AgentId);

	/** For the player: a title ("Mechanic, level 2") and what makes them different. Definition may be null. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Crew")
	void DescribeAgent(FName AgentId, const UDispatchMissionDefinition* Definition, const FDispatchMissionTarget& Target, const TArray<FName>& Team, FText& OutTitle, TArray<FDispatchAgentTrait>& OutTraits);

	virtual void GetChanceTerms_Implementation(const UDispatchMissionDefinition* Definition, const FDispatchMissionTarget& Target, const TArray<FName>& AgentIds, TArray<FDispatchChanceTerm>& OutTerms) {}
	virtual float GetDurationMultiplier_Implementation(const FDispatchActiveMission& Mission, EDispatchMissionState Stage) { return 1.f; }
	virtual float GetDamageMultiplier_Implementation(FName AgentId) { return 1.f; }
	virtual float GetStressMultiplier_Implementation(FName AgentId) { return 1.f; }
	virtual float GetCarryMultiplier_Implementation(FName AgentId) { return 1.f; }
	/** The role of the profile, nothing more. */
	virtual void DescribeAgent_Implementation(FName AgentId, const UDispatchMissionDefinition* Definition, const FDispatchMissionTarget& Target, const TArray<FName>& Team, FText& OutTitle, TArray<FDispatchAgentTrait>& OutTraits);
};

/**
 * How the player takes an offer in person instead of sending a team. The Dispatch has no first person
 * game: by default nothing can be taken. A bridge replaces it (UDispatchSubsystem::SetPlayerService).
 */
UCLASS(Blueprintable)
class DISPATCH_API UDispatchPlayerService : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Dispatch|Player")
	TObjectPtr<UDispatchSubsystem> Dispatch = nullptr;

	/** False with a reason: shown, but refused for now. False without a reason: not a job for the player. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Player")
	bool CanTakeOffer(const FDispatchMissionOffer& Offer, FText& OutReason);

	/** The player goes. OutMessage is shown to them. The service declines the offer if no team can go any more. */
	UFUNCTION(BlueprintNativeEvent, Category = "Dispatch|Player")
	bool TakeOffer(const FDispatchMissionOffer& Offer, FText& OutMessage);

	virtual bool CanTakeOffer_Implementation(const FDispatchMissionOffer& Offer, FText& OutReason) { return false; }
	virtual bool TakeOffer_Implementation(const FDispatchMissionOffer& Offer, FText& OutMessage) { return false; }
};
