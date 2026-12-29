#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GameplayTagContainer.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "Dispatch/Core/DispatchCrewTypes.h"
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

	virtual bool GetGearStats_Implementation(const TSoftObjectPtr<UObject>& Item, FDispatchGearStats& OutStats);
	virtual void OnGearBroken_Implementation(FName AgentId, const FDispatchLoadoutEntry& Entry);
};
