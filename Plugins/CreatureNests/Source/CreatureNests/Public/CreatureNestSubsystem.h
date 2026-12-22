#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "Core/ISaveable.h"
#include "CreatureNestDefinition.h"
#include "CreatureNestSubsystem.generated.h"

class ACreatureNestActor;
class ACreatureNestSite;
class APawn;

/** One nest, alive somewhere in a zone (with or without a loaded level). */
USTRUCT(BlueprintType)
struct CREATURENESTS_API FCreatureNestState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Nest")
	FGuid Id;

	UPROPERTY(BlueprintReadOnly, Category = "Nest")
	TObjectPtr<UCreatureNestDefinition> Definition = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Nest")
	FGameplayTag Zone;

	/** Site it sits on (None = abstract: waiting for a free site of its zone to be loaded). */
	UPROPERTY(BlueprintReadOnly, Category = "Nest")
	FName SiteId;

	/** 0 = fresh seed, 1 = mature. */
	UPROPERTY(BlueprintReadOnly, Category = "Nest")
	float Growth = 0.f;

	/** Health left, 0..1 of the current max (which follows growth). */
	UPROPERTY(BlueprintReadOnly, Category = "Nest")
	float Health01 = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Nest")
	ECreatureNestStage Stage = ECreatureNestStage::Seed;

	/** Found by the player or reported (maps, Dispatch offers). */
	UPROPERTY(BlueprintReadOnly, Category = "Nest")
	bool bKnown = false;

	/** 0 for a starting nest, +1 per spread. */
	UPROPERTY(BlueprintReadOnly, Category = "Nest")
	int32 Generation = 0;

	/** Game time of the next spread try (mature nests). */
	double NextSpreadTime = -1.0;

	/** Real time of the last Event.Nest.Damaged. */
	double LastDamagedEventTime = -1000.0;

	bool IsAlive() const { return Stage != ECreatureNestStage::Destroyed; }
};

/** A hit on a nest, for listeners. */
USTRUCT(BlueprintType)
struct CREATURENESTS_API FCreatureNestHit
{
	GENERATED_BODY()

	/** Hit points lost (after the nest's multiplier). */
	UPROPERTY(BlueprintReadOnly, Category = "Nest")
	float Damage = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Nest")
	FGameplayTag DamageKind;

	/** Where it was hit (the nest itself for abstract damage). */
	UPROPERTY(BlueprintReadOnly, Category = "Nest")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Nest")
	TObjectPtr<AActor> Instigator = nullptr;

	/** The hit killed it. */
	UPROPERTY(BlueprintReadOnly, Category = "Nest")
	bool bKilled = false;
};

/** What a save keeps of one nest (times relative to the save moment). */
USTRUCT()
struct CREATURENESTS_API FCreatureNestSave
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FGuid Id;

	UPROPERTY(SaveGame)
	TSoftObjectPtr<UCreatureNestDefinition> Definition;

	UPROPERTY(SaveGame)
	FGameplayTag Zone;

	UPROPERTY(SaveGame)
	FName SiteId;

	UPROPERTY(SaveGame)
	float Growth = 0.f;

	UPROPERTY(SaveGame)
	float Health01 = 1.f;

	UPROPERTY(SaveGame)
	bool bKnown = false;

	UPROPERTY(SaveGame)
	int32 Generation = 0;

	UPROPERTY(SaveGame)
	double NextSpreadIn = -1.0;
};

USTRUCT()
struct CREATURENESTS_API FCreatureNestsSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	TArray<FCreatureNestSave> Nests;

	/** Starting nests of the settings were placed. */
	UPROPERTY(SaveGame)
	bool bStartingNestsPlaced = false;

	/** Sites whose own starting nest was already laid (once per game, even if it was destroyed). */
	UPROPERTY(SaveGame)
	TArray<FName> SeededSites;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCreatureNestChanged, const FCreatureNestState&, Nest, FGameplayTag, EventTag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCreatureNestHurt, const FCreatureNestState&, Nest, const FCreatureNestHit&, Hit);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnCreatureNestChangedNative, const FCreatureNestState& /*Nest*/, const FGameplayTag& /*EventTag (Event.Nest.*)*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnCreatureNestHurtNative, const FCreatureNestState& /*Nest*/, const FCreatureNestHit& /*Hit*/);
/** A creature is about to come out of a nest: deferred spawn, not finished yet (set its territory, its team...). */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnCreatureNestSpawning, ACreatureNestActor* /*Nest*/, APawn* /*Creature*/);

/**
 * Every nest of the game (survives level changes, saved as global record "CreatureNests").
 *
 * - Nests live in zones (gameplay tags, hierarchical), on the game clock: they grow (Seed ->
 *   Growing -> Mature), heal, and mature ones spread to their zone or a linked zone (settings).
 *   Bridges may speed up or slow down growth per nest or per zone (light, power cuts...).
 * - A nest without a site is abstract. When a level with ACreatureNestSite actors of its zone is
 *   loaded, it takes a free site and a nest actor shows it (spawns creatures, can be shot, burnt...).
 * - Pressure: each live nest weighs on its zone by stage (GetZonePressure). Bridges turn it into
 *   zone danger, drained resources, creature aggression, Dispatch offers.
 * - Damage by kind (Nest.Damage.*) with resistances; abstract damage for whole zones (purge).
 * - Every change: delegates + bus Event.Nest.* (see CreatureNestsTags.h).
 *
 * Console: nests.list, nests.seed <zone> [definition] [growth], nests.grow <hours>,
 * nests.damage <zone> <amount> [kind], nests.reveal [zone], nests.clear, nests.debug 0/1.
 */
UCLASS()
class CREATURENESTS_API UCreatureNestSubsystem : public UGameInstanceSubsystem, public FTickableGameObject, public ISaveable
{
	GENERATED_BODY()

public:
	//~ USubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	//~ FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }
	virtual bool IsTickableInEditor() const override { return false; }

	static UCreatureNestSubsystem* Get(const UObject* WorldContextObject);

	// ---- Reading ----

	UFUNCTION(BlueprintPure, Category = "Creature Nests")
	TArray<FCreatureNestState> GetNests() const { return Nests; }

	UFUNCTION(BlueprintCallable, Category = "Creature Nests")
	bool GetNest(FGuid NestId, FCreatureNestState& OutNest) const;

	/** Live nests in Zone (and its child zones). bKnownOnly: only the ones found. */
	UFUNCTION(BlueprintPure, Category = "Creature Nests")
	TArray<FCreatureNestState> GetNestsInZone(FGameplayTag Zone, bool bIncludeChildZones = true, bool bKnownOnly = false) const;

	/** Sum of the pressure of the live nests of Zone (and its child zones). */
	UFUNCTION(BlueprintPure, Category = "Creature Nests")
	float GetZonePressure(FGameplayTag Zone, bool bIncludeChildZones = true, bool bKnownOnly = false) const;

	/** Every zone with at least one live nest -> its pressure (exact zones, no parents). */
	UFUNCTION(BlueprintPure, Category = "Creature Nests")
	TMap<FGameplayTag, float> GetInfestedZones(bool bKnownOnly = false) const;

	UFUNCTION(BlueprintPure, Category = "Creature Nests")
	int32 GetNestCount() const { return Nests.Num(); }

	/** Max hit points of a nest now. */
	UFUNCTION(BlueprintPure, Category = "Creature Nests")
	static float GetMaxHealth(const FCreatureNestState& Nest);

	/** Every nest kind known (settings + ones seeded by hand). */
	TArray<UCreatureNestDefinition*> GetDefinitions() const { return ObjectPtrDecay(Definitions); }

	/** Zones a nest of Zone may spread to (links of the settings, either side matching). */
	TArray<FGameplayTag> GetLinkedZones(FGameplayTag Zone) const;

	// ---- Control ----

	/** Lays a nest. SiteId None = abstract (takes a free site of its zone when one is loaded). Returns its id. */
	UFUNCTION(BlueprintCallable, Category = "Creature Nests")
	FGuid SeedNest(UCreatureNestDefinition* Definition, FGameplayTag Zone, float Growth = 0.f, FName SiteId = NAME_None, bool bKnown = false);

	/** Hurts a nest (Amount before its multiplier for DamageKind). Returns true if it died. */
	UFUNCTION(BlueprintCallable, Category = "Creature Nests")
	bool DamageNest(FGuid NestId, float Amount, FGameplayTag DamageKind, AActor* Instigator = nullptr, FVector Location = FVector::ZeroVector);

	/** Abstract damage on the nests of a zone (a team purging it, a fire): the biggest first. MaxNests < 0 = all. Returns how many died. */
	UFUNCTION(BlueprintCallable, Category = "Creature Nests")
	int32 DamageNestsInZone(FGameplayTag Zone, float Amount, FGameplayTag DamageKind, int32 MaxNests = -1, bool bIncludeChildZones = true);

	/** Removes a nest at once (counts as destroyed by DamageKind). */
	UFUNCTION(BlueprintCallable, Category = "Creature Nests")
	void DestroyNest(FGuid NestId, FGameplayTag DamageKind);

	UFUNCTION(BlueprintCallable, Category = "Creature Nests")
	void MarkNestKnown(FGuid NestId);

	/** Every nest of Zone becomes known (a scout report). Returns how many were new. */
	UFUNCTION(BlueprintCallable, Category = "Creature Nests")
	int32 MarkZoneNestsKnown(FGameplayTag Zone, bool bIncludeChildZones = true);

	/** Growth multiplier for one nest from one source (1 removes it). Not saved: sources set it again. */
	UFUNCTION(BlueprintCallable, Category = "Creature Nests")
	void SetNestGrowthModifier(FGuid NestId, FName Source, float Multiplier);

	/** Growth multiplier for every nest of Zone and its child zones from one source (1 removes it). Not saved. */
	UFUNCTION(BlueprintCallable, Category = "Creature Nests")
	void SetZoneGrowthModifier(FGameplayTag Zone, FName Source, float Multiplier);

	/** Growth multiplier of a nest now (modifiers x settings). */
	UFUNCTION(BlueprintPure, Category = "Creature Nests")
	float GetGrowthMultiplier(FGuid NestId) const;

	/** Holds growth and spread (scripted scenes, tutorial). Damage still works. */
	UFUNCTION(BlueprintCallable, Category = "Creature Nests")
	void SetPaused(FName Reason, bool bPaused);

	/** Runs the simulation forward (debug, sleeping). */
	UFUNCTION(BlueprintCallable, Category = "Creature Nests")
	void AdvanceHours(float Hours);

	/** New game: no nest; the starting nests come back on the next tick. */
	UFUNCTION(BlueprintCallable, Category = "Creature Nests")
	void ResetNests();

	// ---- Sites and actors (called by them) ----

	void RegisterSite(ACreatureNestSite* Site);
	void UnregisterSite(ACreatureNestSite* Site);
	ACreatureNestSite* FindSite(FName SiteId) const;

	void RegisterNestActor(ACreatureNestActor* Actor);
	void UnregisterNestActor(ACreatureNestActor* Actor);

	/** The actor showing a nest, if its level is loaded. */
	UFUNCTION(BlueprintPure, Category = "Creature Nests")
	ACreatureNestActor* FindNestActor(FGuid NestId) const;

	/** Every nest actor in loaded levels. */
	UFUNCTION(BlueprintPure, Category = "Creature Nests")
	TArray<ACreatureNestActor*> GetNestActors() const;

	/** Nest actors within Radius of Location. */
	TArray<ACreatureNestActor*> GetNestActorsInRadius(const FVector& Location, float Radius) const;

	/** A bridge can tell sites without a zone which zone they stand in. */
	void SetZoneResolver(TFunction<FGameplayTag(const FVector&)> InResolver) { ZoneResolver = MoveTemp(InResolver); }
	FGameplayTag ResolveZoneAt(const FVector& Location) const { return ZoneResolver ? ZoneResolver(Location) : FGameplayTag(); }

	/** A bridge can give zones their player-facing names (zone definitions). */
	void SetZoneNameResolver(TFunction<FText(const FGameplayTag&)> InResolver) { ZoneNameResolver = MoveTemp(InResolver); }

	/** Player-facing name of a zone: from the resolver, else the last part of its tag. */
	UFUNCTION(BlueprintPure, Category = "Creature Nests")
	FText GetZoneDisplayName(FGameplayTag Zone) const;

	/** Called by nest actors around a creature spawn (deferred). */
	void BroadcastSpawning(ACreatureNestActor* Nest, APawn* Creature) { OnCreatureSpawning.Broadcast(Nest, Creature); }
	void NotifyCreatureSpawned(ACreatureNestActor* Nest, APawn* Creature);

	// ---- Events ----

	/** Any change of a nest (EventTag = Event.Nest.*). */
	UPROPERTY(BlueprintAssignable, Category = "Creature Nests")
	FOnCreatureNestChanged OnNestChanged;

	UPROPERTY(BlueprintAssignable, Category = "Creature Nests")
	FOnCreatureNestHurt OnNestHurt;

	FOnCreatureNestChangedNative OnNestChangedNative;
	FOnCreatureNestHurtNative OnNestHurtNative;
	FOnCreatureNestSpawning OnCreatureSpawning;
	/** Nests changed without an event each (save loaded, reset, late zones): listeners rebuild. */
	FSimpleMulticastDelegate OnNestsRestoredNative;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

	/** Debug overlay (nests.debug). */
	static bool bDebugDraw;

private:
	double Now() const;
	double HoursToSeconds(float Hours) const;
	void LoadDefinitions();
	void Simulate(double DeltaGameSeconds);
	void PlaceStartingNests();
	void TrySpread(FCreatureNestState& Parent, double Time, TArray<FCreatureNestState>& OutNewNests);
	bool PickSpreadZone(const FCreatureNestState& Parent, FGameplayTag& OutZone);
	int32 CountNestsInZone(const FGameplayTag& Zone) const;
	void ScheduleSpread(FCreatureNestState& Nest, double Time);
	FCreatureNestState* FindNestMutable(const FGuid& NestId);
	/** Damage after resistances. True if the nest died. */
	bool ApplyFinalDamage(const FGuid& NestId, float Damage, const FGameplayTag& Kind, AActor* Instigator, const FVector& Location);
	void AssignSites();
	void SyncSite(ACreatureNestSite* Site);
	void SyncNestVisual(const FCreatureNestState& Nest);
	void RemoveDestroyed();
	void Notify(const FCreatureNestState& Nest, const FGameplayTag& EventTag, float Magnitude, FName Name = NAME_None, AActor* Instigator = nullptr, FGameplayTag ExtraTag = FGameplayTag());
	UFUNCTION()
	void HandleClockRebased(double Delta);

	UPROPERTY()
	TArray<FCreatureNestState> Nests;

	UPROPERTY()
	TArray<TObjectPtr<UCreatureNestDefinition>> Definitions;

	TMap<FName, TWeakObjectPtr<ACreatureNestSite>> Sites;
	TArray<TWeakObjectPtr<ACreatureNestActor>> NestActors;
	TMap<FGuid, TMap<FName, float>> NestModifiers;
	TMap<FGameplayTag, TMap<FName, float>> ZoneModifiers;
	TSet<FName> PauseReasons;
	TSet<FName> SeededSites;
	TFunction<FGameplayTag(const FVector&)> ZoneResolver;
	TFunction<FText(const FGameplayTag&)> ZoneNameResolver;
	double LastSimTime = -1.0;
	bool bStartingNestsPlaced = false;
	bool bSitesDirty = false;
	bool bClockBound = false;
	FRandomStream Rng;
};
