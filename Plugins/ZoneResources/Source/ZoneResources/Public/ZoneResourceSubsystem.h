#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "ZoneResourceTypes.h"
#include "ZoneResourceSubsystem.generated.h"

class UZoneDefinition;
class AZoneVolume;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnZoneStockChanged, FGameplayTag, Zone, FGameplayTag, Resource, float, NewAmount, float, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnZoneResourceDepleted, FGameplayTag, Zone, FGameplayTag, Resource);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnZoneDangerChanged, FGameplayTag, Zone, float, NewDanger01);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnZoneDiscovered, FGameplayTag, Zone);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnZoneStocksRestored);

/**
 * The memory of what is left where. One stock per (zone, resource), shared by everyone who takes
 * from the world: the crew sent by the Dispatch, the player looting a locker, an event. Empty the
 * kitchen yourself and the crew will have to go further for food.
 *
 * Zones are Zone.* tags (hierarchical). Every "Zone" argument accepts a parent zone: asking
 * Zone.Quarter for food sums Zone.Quarter.Deck1, Deck2... (bIncludeChildZones).
 *
 * Saved through SaveFramework (global record "ZoneResources").
 */
UCLASS()
class ZONERESOURCES_API UZoneResourceSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Convenience getter from any world object. */
	static UZoneResourceSubsystem* Get(const UObject* WorldContextObject);

	// ---------- Zones ----------

	/** Adds a zone (assets are registered automatically, see Project Settings). Initialises its stocks if new. */
	UFUNCTION(BlueprintCallable, Category = "Zone Resources")
	void RegisterZone(UZoneDefinition* Definition);

	/** The asset of this zone, or of its closest parent that has one (unless bExactOnly). */
	UFUNCTION(BlueprintPure, Category = "Zone Resources", meta = (Categories = "Zone"))
	UZoneDefinition* GetZoneDefinition(FGameplayTag Zone, bool bExactOnly = false) const;

	UFUNCTION(BlueprintPure, Category = "Zone Resources")
	TArray<UZoneDefinition*> GetAllZones() const;

	/** Registered zones under Zone (Zone itself excluded). */
	UFUNCTION(BlueprintPure, Category = "Zone Resources", meta = (Categories = "Zone"))
	TArray<UZoneDefinition*> GetChildZones(FGameplayTag Zone) const;

	/** Travel cost of the zone (closest asset up the hierarchy), -1 if unknown. */
	UFUNCTION(BlueprintPure, Category = "Zone Resources", meta = (Categories = "Zone"))
	float GetTravelCost(FGameplayTag Zone) const;

	/** Base danger + live modifiers of the zone and its parents, clamped 0..1. */
	UFUNCTION(BlueprintPure, Category = "Zone Resources", meta = (Categories = "Zone"))
	float GetDanger(FGameplayTag Zone) const;

	/**
	 * Adds or replaces a live danger change for a zone, owned by Source (e.g. "PowerCut").
	 * Value 0 removes it. Applies to child zones too.
	 */
	UFUNCTION(BlueprintCallable, Category = "Zone Resources", meta = (Categories = "Zone"))
	void SetDangerModifier(FGameplayTag Zone, FName Source, float Value);

	/** Current value of one danger modifier (0 when absent). */
	UFUNCTION(BlueprintPure, Category = "Zone Resources", meta = (Categories = "Zone"))
	float GetDangerModifier(FGameplayTag Zone, FName Source) const;

	/**
	 * Adds Delta to the modifier Zone/Source (creates it). Handy for "a team saw a creature there".
	 * It fades day after day (settings, DangerFadePerDay01).
	 */
	UFUNCTION(BlueprintCallable, Category = "Zone Resources", meta = (Categories = "Zone"))
	void AddDangerModifier(FGameplayTag Zone, FName Source, float Delta, float MinValue = -1.f, float MaxValue = 1.f);

	UFUNCTION(BlueprintCallable, Category = "Zone Resources")
	void ClearDangerModifiersFromSource(FName Source);

	/** Discovery: zones not bKnownAtStart stay hidden from bOnlyKnownZones queries until marked. */
	UFUNCTION(BlueprintCallable, Category = "Zone Resources", meta = (Categories = "Zone"))
	void MarkZoneKnown(FGameplayTag Zone);

	/** True if the zone or one of its parents is known. */
	UFUNCTION(BlueprintPure, Category = "Zone Resources", meta = (Categories = "Zone"))
	bool IsZoneKnown(FGameplayTag Zone) const;

	// ---------- Stocks ----------

	/** Units of Resource (child resource tags included) in Zone (child zones included if asked). */
	UFUNCTION(BlueprintPure, Category = "Zone Resources")
	float GetStock(UPARAM(meta = (Categories = "Zone")) FGameplayTag Zone, UPARAM(meta = (Categories = "Resource")) FGameplayTag Resource, bool bIncludeChildZones = true) const;

	/** Sum of the caps (0 when uncapped). */
	UFUNCTION(BlueprintPure, Category = "Zone Resources")
	float GetMaxStock(FGameplayTag Zone, FGameplayTag Resource, bool bIncludeChildZones = true) const;

	/** Stock / cap (0..1); 1 when uncapped and not empty, 0 when nothing. */
	UFUNCTION(BlueprintPure, Category = "Zone Resources")
	float GetFullness(FGameplayTag Zone, FGameplayTag Resource, bool bIncludeChildZones = true) const;

	/** Every live stock line of Zone (and children). */
	UFUNCTION(BlueprintPure, Category = "Zone Resources")
	TArray<FZoneResourceStockState> GetStocksInZone(FGameplayTag Zone, bool bIncludeChildZones = true) const;

	/**
	 * Removes up to Amount units, from Zone first then its children (nearest first).
	 * Returns what was actually taken (less when the zone runs dry).
	 */
	UFUNCTION(BlueprintCallable, Category = "Zone Resources")
	float TakeResource(FGameplayTag Zone, FGameplayTag Resource, float Amount, bool bIncludeChildZones = true);

	/**
	 * Adds units to Zone's exact line for Resource (creates it, uncapped, when missing).
	 * Returns what was actually added (cap respected when bClampToMax).
	 */
	UFUNCTION(BlueprintCallable, Category = "Zone Resources")
	float AddResource(FGameplayTag Zone, FGameplayTag Resource, float Amount, bool bClampToMax = true);

	/** Finds zones holding a resource, sorted (see FZoneResourceQuery). */
	UFUNCTION(BlueprintCallable, Category = "Zone Resources")
	TArray<FZoneResourceQueryResult> FindZonesWithResource(const FZoneResourceQuery& Query) const;

	/** Best single zone for the query. False when none. */
	UFUNCTION(BlueprintCallable, Category = "Zone Resources")
	bool FindBestZoneWithResource(const FZoneResourceQuery& Query, FZoneResourceQueryResult& OutResult) const;

	/** Every resource tag present somewhere (for UIs). */
	UFUNCTION(BlueprintPure, Category = "Zone Resources")
	FGameplayTagContainer GetAllKnownResources() const;

	/** Applies RegenPerDay to every stock (call it when the game day changes; fractions allowed). */
	UFUNCTION(BlueprintCallable, Category = "Zone Resources")
	void AdvanceDays(float Days);

	/**
	 * What grows back in Zone (its sub-zones too) is multiplied by Multiplier, for Source: 0 while a
	 * real farm replaces it, 0.5 during a drought. Child resources too. The same Source, Zone and
	 * Resource replace the old value; 1 removes it; sources multiply. Not saved: sources give it again.
	 */
	UFUNCTION(BlueprintCallable, Category = "Zone Resources")
	void SetRegenMultiplier(FGameplayTag Zone, FGameplayTag Resource, FName Source, float Multiplier);

	UFUNCTION(BlueprintPure, Category = "Zone Resources")
	float GetRegenMultiplier(FGameplayTag Zone, FGameplayTag Resource) const;

	/** New game: every stock back to its InitialAmount, modifiers and discoveries cleared. */
	UFUNCTION(BlueprintCallable, Category = "Zone Resources")
	void ResetAllStocks();

	// ---------- Places ----------

	/** Zone of the highest-priority (then smallest) Zone Volume containing Location. Empty tag if none. */
	UFUNCTION(BlueprintPure, Category = "Zone Resources")
	FGameplayTag FindZoneAtLocation(FVector Location) const;

	/** Volumes of a zone (child zones included), e.g. to place a dispatch marker or spawn something there. */
	UFUNCTION(BlueprintPure, Category = "Zone Resources")
	TArray<AZoneVolume*> GetVolumesOfZone(FGameplayTag Zone, bool bIncludeChildZones = true) const;

	void RegisterZoneVolume(AZoneVolume* Volume);
	void UnregisterZoneVolume(AZoneVolume* Volume);

	// ---------- Save ----------

	UFUNCTION(BlueprintPure, Category = "Zone Resources|Save")
	FZoneResourcesSaveData ExportSaveData() const;

	UFUNCTION(BlueprintCallable, Category = "Zone Resources|Save")
	void ImportSaveData(const FZoneResourcesSaveData& Data);

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

	// ---------- Events ----------

	UPROPERTY(BlueprintAssignable, Category = "Zone Resources")
	FOnZoneStockChanged OnStockChanged;

	/** A stock line reached 0. */
	UPROPERTY(BlueprintAssignable, Category = "Zone Resources")
	FOnZoneResourceDepleted OnResourceDepleted;

	UPROPERTY(BlueprintAssignable, Category = "Zone Resources")
	FOnZoneDangerChanged OnDangerChanged;

	UPROPERTY(BlueprintAssignable, Category = "Zone Resources")
	FOnZoneDiscovered OnZoneDiscovered;

	/** After a load or a reset: refresh anything showing stocks. */
	UPROPERTY(BlueprintAssignable, Category = "Zone Resources")
	FOnZoneStocksRestored OnStocksRestored;

private:
	void DiscoverZoneAssets();
	void InitStocksFor(const UZoneDefinition* Definition, bool bOverwrite);
	FZoneResourceStockState* FindLine(FGameplayTag Zone, FGameplayTag Resource);
	void ChangeLine(FZoneResourceStockState& Line, float Delta);
	/** Danger left by past events is forgotten little by little. */
	void FadeDangers(float Days);
	/** Zone itself first, then registered descendants, by travel cost. */
	TArray<FGameplayTag> GetZoneAndChildrenOrdered(FGameplayTag Zone, bool bIncludeChildZones) const;
	static bool IsZoneUnder(const FGameplayTag& Candidate, const FGameplayTag& Root);

	UPROPERTY(Transient)
	TMap<FGameplayTag, TObjectPtr<UZoneDefinition>> Zones;

	/** Live stocks by zone (exact zone tag). */
	TMap<FGameplayTag, TArray<FZoneResourceStockState>> Stocks;

	TArray<FZoneDangerModifier> DangerModifiers;

	struct FRegenMultiplier
	{
		FGameplayTag Zone;
		FGameplayTag Resource;
		FName Source;
		float Value = 1.f;
	};
	TArray<FRegenMultiplier> RegenMultipliers;

	FGameplayTagContainer KnownZones;

	TArray<TWeakObjectPtr<AZoneVolume>> Volumes;
};
