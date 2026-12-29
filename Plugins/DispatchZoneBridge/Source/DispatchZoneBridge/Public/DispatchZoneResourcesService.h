#pragma once

#include "CoreMinimal.h"
#include "Dispatch/Core/DispatchServices.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DispatchZoneResourcesService.generated.h"

class UZoneResourceSubsystem;

/**
 * The Dispatch's view of the world, backed by ZoneResources:
 *  - an offer bringing food back goes to a KNOWN zone that still has food, picked by the mission's
 *    zone preference (nearest, safest, richest, balanced), never to a zone already used;
 *  - the haul is really taken from that zone's stock (the FPS loot draws from the same stock);
 *  - danger reported by events raises the zone's live danger (shared with everything reading it);
 *  - a zone where a crew member vanished becomes more dangerous for a while.
 */
UCLASS(Blueprintable)
class DISPATCHZONEBRIDGE_API UDispatchZoneResourcesService : public UDispatchZoneService
{
	GENERATED_BODY()

public:
	/** Danger added to a zone where a crew member went missing or died (source "Dispatch.Losses"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Zones", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DangerPerLostAgent01 = 0.1f;

	/** Dispatch days also regenerate zone stocks (off when another system drives ZoneResources::AdvanceDays). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Zones")
	bool bAdvanceZoneStocksWithDispatchDays = true;

	/**
	 * Among the best zones, how many the offer may pick from (1 = always the best).
	 * A little variety keeps the Dispatch from sending everyone to the same kitchen.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dispatch|Zones", meta = (ClampMin = "1", ClampMax = "5"))
	int32 PickAmongBest = 2;

	virtual bool ResolveTarget_Implementation(UDispatchMissionDefinition* Definition, const TArray<FGameplayTag>& BusyZones, int32 Seed, FDispatchMissionTarget& OutTarget) override;
	virtual float CollectResource_Implementation(const FDispatchMissionTarget& Target, FGameplayTag Resource, float Wanted) override;
	virtual bool CollectBonusFind_Implementation(const FDispatchMissionTarget& Target, int32 Seed, float Amount, FDispatchHaulEntry& OutHaul) override;
	virtual float GetZoneDanger_Implementation(const FDispatchMissionTarget& Target) override;
	virtual void ReportZoneDanger_Implementation(FGameplayTag Zone, FName Source, float Delta) override;
	virtual void DiscoverZone_Implementation(FGameplayTag Zone) override;
	virtual void OnAgentLost_Implementation(FName AgentId, FGameplayTag Zone, EDispatchAgentStatus Status) override;
	virtual bool GetZoneWorldLocation_Implementation(FGameplayTag Zone, FVector& OutLocation) override;
	virtual FGameplayTag FindZoneAtLocation_Implementation(FVector Location) override;
	virtual void OnDaysPassed_Implementation(float Days) override;
	virtual bool IsZoneKnown_Implementation(FGameplayTag Zone) override;

	UZoneResourceSubsystem* GetZones() const;

	/** Fills a target from a zone asset (name, traits, travel cost, live danger). */
	void FillTargetFromZone(FGameplayTag Zone, FDispatchMissionTarget& OutTarget) const;
};

/**
 * Installs UDispatchZoneResourcesService in the Dispatch when the game instance starts.
 * Nothing to place: enabling the plugin is enough. ServiceClass can be a Blueprint subclass.
 */
UCLASS()
class DISPATCHZONEBRIDGE_API UDispatchZoneBridgeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintPure, Category = "Dispatch|Zones")
	UDispatchZoneResourcesService* GetService() const { return Service; }

private:
	UPROPERTY(Transient)
	TObjectPtr<UDispatchZoneResourcesService> Service;
};
