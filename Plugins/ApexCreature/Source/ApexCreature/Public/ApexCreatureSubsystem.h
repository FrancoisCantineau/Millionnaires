#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "Core/ISaveable.h"
#include "ApexCreatureSettings.h"
#include "ApexCreatureSubsystem.generated.h"

class APawn;
class UApexCreatureDefinition;
class UApexLureComponent;

UENUM(BlueprintType)
enum class EApexPhase : uint8
{
	/** Asleep: resting, then getting hungry. */
	Dormant,
	/** Awake somewhere, moving from zone to zone. */
	Prowling,
	/** In the player's zone, unseen: omens. */
	Near,
	/** It has a body. */
	Manifested,
	/** Its body is fading out. */
	Leaving
};

/** Why a visit ended. */
UENUM(BlueprintType)
enum class EApexOutcome : uint8
{
	/** It fed enough. */
	Sated,
	/** Driven off (weapons, scripts). */
	Repelled,
	/** Nothing left to feed on. */
	Starved,
	/** Its time was up. */
	Bored
};

USTRUCT()
struct APEXCREATURE_API FApexCreatureSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	bool bAwake = false;

	UPROPERTY(SaveGame)
	FGameplayTag Zone;

	UPROPERTY(SaveGame)
	float Appetite = 0.f;

	/** Game seconds. */
	UPROPERTY(SaveGame)
	double RestLeft = 0.0;

	UPROPERTY(SaveGame)
	double VisitLeft = 0.0;

	UPROPERTY(SaveGame)
	double ZoneLeft = 0.0;

	UPROPERTY(SaveGame)
	float Satiety = 0.f;

	UPROPERTY(SaveGame)
	int32 Visits = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnApexPhaseChanged, EApexPhase, OldPhase, EApexPhase, NewPhase);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnApexPhaseChangedNative, EApexPhase /*Old*/, EApexPhase /*New*/);
/** LinkSource = None for a link of the settings, else the source given to SetExtraLinks. */
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnApexMovedNative, const FGameplayTag& /*From*/, const FGameplayTag& /*To*/, FName /*LinkSource*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnApexDrankNative, const FVector& /*Location*/, float /*Satiety*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnApexZoneDrainedNative, const FGameplayTag& /*Zone*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnApexLeftNative, EApexOutcome);

/**
 * The one rare creature of the game (lives on the game instance, saved as "ApexCreature").
 *
 * Dormant: rests, then its appetite rises to 1 with the game clock (faster with AddAppetite and
 * appetite sources). Prowling: it wakes far from the player and hops along the zone links, towards
 * attractive zones; attraction 0 = it cannot enter. Near: it is where the player is, omens grow
 * (GetPresence01). Manifested: its pawn is there. It leaves when fed (NotifyDrank), starved (zone
 * attraction 0 for a while), driven off (Repel) or bored.
 *
 * Bridges give it: where the player is (AddZoneResolver), what draws it (SetZoneAttraction),
 * other ways to travel (SetExtraLinks), where to appear (SetAppearResolver).
 *
 * Console: apex.status, apex.wake [zone], apex.near, apex.show, apex.leave, apex.reset,
 * apex.debug 0/1.
 */
UCLASS()
class APEXCREATURE_API UApexCreatureSubsystem : public UGameInstanceSubsystem, public FTickableGameObject, public ISaveable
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

	static UApexCreatureSubsystem* Get(const UObject* WorldContextObject);

	// ---- Reading ----

	UFUNCTION(BlueprintPure, Category = "Apex Creature")
	EApexPhase GetPhase() const { return Phase; }

	UFUNCTION(BlueprintPure, Category = "Apex Creature")
	UApexCreatureDefinition* GetDefinition() const { return Definition; }

	/** Zone it is in (invalid while dormant, or in a game without zones). */
	UFUNCTION(BlueprintPure, Category = "Apex Creature")
	FGameplayTag GetZone() const { return Zone; }

	UFUNCTION(BlueprintPure, Category = "Apex Creature")
	APawn* GetApexPawn() const { return Pawn.Get(); }

	UFUNCTION(BlueprintPure, Category = "Apex Creature")
	float GetAppetite() const { return Appetite; }

	/** 0..1: how full it is during this visit. It leaves at 1. */
	UFUNCTION(BlueprintPure, Category = "Apex Creature")
	float GetSatiety() const { return Satiety; }

	/** 0..1, how strongly the player should feel it: a little next door, growing when near, 1 with a body. */
	UFUNCTION(BlueprintPure, Category = "Apex Creature")
	float GetPresence01() const;

	UFUNCTION(BlueprintPure, Category = "Apex Creature")
	int32 GetVisitCount() const { return Visits; }

	/** Zone the player is in, from the resolvers (invalid if unknown). */
	UFUNCTION(BlueprintPure, Category = "Apex Creature")
	FGameplayTag GetPlayerZone() const { return PlayerZone; }

	/** 0 = it cannot go there. */
	UFUNCTION(BlueprintPure, Category = "Apex Creature")
	float GetZoneAttraction(FGameplayTag InZone) const;

	/** True if one zone is the other, or inside it. */
	static bool ZonesOverlap(const FGameplayTag& A, const FGameplayTag& B);

	/** Player-facing name of a zone: from the name resolvers, else the last part of its tag. */
	FText GetZoneDisplayName(const FGameplayTag& InZone) const;

	const TArray<TWeakObjectPtr<UApexLureComponent>>& GetLures() const { return Lures; }

	// ---- Driving it ----

	/** Adds to its appetite once (a loud mistake, a script). 1 = hungry. */
	UFUNCTION(BlueprintCallable, Category = "Apex Creature")
	void AddAppetite(float Amount);

	/** Appetite per game hour from one source while it lasts (0 removes it). Not saved. */
	UFUNCTION(BlueprintCallable, Category = "Apex Creature")
	void SetAppetiteSource(FName Source, float PerHour);

	/** Multiplies the attraction of a zone and its child zones (1 removes it, 0 closes it). Not saved. */
	UFUNCTION(BlueprintCallable, Category = "Apex Creature")
	void SetZoneAttraction(FGameplayTag InZone, FName Source, float Multiplier);

	/** Other ways to travel, replaced as a whole per source (empty removes them). Not saved. */
	void SetExtraLinks(FName Source, const TArray<FApexZoneLink>& Links);

	/** It fed: Amount of its hunger (1 = full, it leaves). Restarts starvation. */
	UFUNCTION(BlueprintCallable, Category = "Apex Creature")
	void NotifyDrank(FVector Location, float Amount);

	/** Its body caught the player. */
	UFUNCTION(BlueprintCallable, Category = "Apex Creature")
	void NotifyTouched(AActor* Victim);

	/** Wears down its will to stay (1 = it leaves at once). Only while it has a body. */
	UFUNCTION(BlueprintCallable, Category = "Apex Creature")
	void Repel(float Amount);

	/** Wakes it now. InZone invalid = its own choice. False if it is already awake or nowhere can take it. */
	UFUNCTION(BlueprintCallable, Category = "Apex Creature")
	bool Wake(FGameplayTag InZone);

	/** Brings it to the player's zone now (safe zones included: for scripts and tests). */
	UFUNCTION(BlueprintCallable, Category = "Apex Creature")
	bool BringNear();

	/** Skips the omens. False if there is nowhere to appear. */
	UFUNCTION(BlueprintCallable, Category = "Apex Creature")
	bool ShowNow();

	/** Ends the visit now. */
	UFUNCTION(BlueprintCallable, Category = "Apex Creature")
	void EndVisit(EApexOutcome Outcome);

	/** Holds everything but a visit in progress (tutorial, scripted scene). */
	UFUNCTION(BlueprintCallable, Category = "Apex Creature")
	void SetPaused(FName Reason, bool bPaused);

	UFUNCTION(BlueprintCallable, Category = "Apex Creature")
	void ResetApex();

	// ---- Given by bridges ----

	/** Tells which zone a place is in. The highest priority that answers wins. Null removes it. */
	void AddZoneResolver(FName Source, int32 Priority, TFunction<FGameplayTag(const FVector&)> Resolver);

	/** Gives the player-facing name of a zone (empty = unknown). The highest priority that answers wins. Null removes it. */
	void AddZoneNameResolver(FName Source, int32 Priority, TFunction<FText(const FGameplayTag&)> Resolver);

	/** Finds where it takes a body around the player (feet, on the floor). Null = random reachable point out of sight. */
	void SetAppearResolver(TFunction<bool(UWorld&, APawn& /*Player*/, FVector& /*OutFeet*/)> Resolver) { AppearResolver = MoveTemp(Resolver); }

	void RegisterLure(UApexLureComponent* Lure);
	void UnregisterLure(UApexLureComponent* Lure);

	// ---- Events ----

	UPROPERTY(BlueprintAssignable, Category = "Apex Creature")
	FOnApexPhaseChanged OnPhaseChanged;

	FOnApexPhaseChangedNative OnPhaseChangedNative;
	FOnApexMovedNative OnMovedNative;
	FOnApexDrankNative OnDrankNative;
	FOnApexZoneDrainedNative OnZoneDrainedNative;
	FOnApexLeftNative OnLeftNative;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

	static bool bDebugDraw;

private:
	struct FZoneResolver
	{
		FName Source;
		int32 Priority = 0;
		TFunction<FGameplayTag(const FVector&)> Resolve;
	};

	struct FZoneNameResolver
	{
		FName Source;
		int32 Priority = 0;
		TFunction<FText(const FGameplayTag&)> Resolve;
	};

	struct FNeighbour
	{
		FGameplayTag Zone;
		FName Source;
	};

	double Now() const;
	double HoursToSeconds(float Hours) const;
	float RandomInRange(const FVector2D& Range);
	APawn* GetPlayer() const;

	void Simulate(double DeltaGameSeconds);
	void TickEncounter(float DeltaTime);
	void UpdatePlayerZone();

	bool HasZones() const;
	bool IsSafe(const FGameplayTag& InZone) const;
	/** The zone of the links that contains InZone (the closest one), or invalid. */
	FGameplayTag FindNode(const FGameplayTag& InZone) const;
	void GetNodes(TArray<FGameplayTag>& OutNodes) const;
	void GetNeighbours(const FGameplayTag& InZone, TArray<FNeighbour>& OutNeighbours) const;
	bool PickEntryZone(FGameplayTag& OutZone);
	/** Goes to a neighbour. False if none can take it. */
	bool Hop();
	bool IsWithPlayer() const;

	void SetPhase(EApexPhase NewPhase);
	void EnterNear();
	bool TryManifest();
	bool FindFallbackSpot(UWorld& World, APawn& Player, FVector& OutFeet) const;
	/** The body fades and goes; the visit continues without it. */
	void BeginFade();
	void DestroyPawn();
	void FallAsleep(EApexOutcome Outcome);
	void DrainZone();
	void Publish(const FGameplayTag& EventTag, float Magnitude = 0.f, FName Name = NAME_None, const FVector* Location = nullptr, AActor* Instigator = nullptr) const;

	UFUNCTION()
	void HandlePawnDestroyed(AActor* Actor);

	UFUNCTION()
	void HandleClockRebased(double Delta);

	UPROPERTY(Transient)
	TObjectPtr<UApexCreatureDefinition> Definition;

	EApexPhase Phase = EApexPhase::Dormant;
	FGameplayTag Zone;
	FGameplayTag PreviousZone;
	FGameplayTag PlayerZone;
	TWeakObjectPtr<APawn> Pawn;

	float Appetite = 0.f;
	float Satiety = 0.f;
	float Resolve = 1.f;
	int32 Visits = 0;

	/** Game seconds left. */
	double RestLeft = 0.0;
	double VisitLeft = 0.0;
	double ZoneLeft = 0.0;
	double LastSimTime = -1.0;

	/** Real seconds. */
	float OmenDuration = 1.f;
	float OmenElapsed = 0.f;
	float BodyElapsed = 0.f;
	float StarveElapsed = 0.f;
	float FadeLeft = 0.f;
	float RetryTimer = 0.f;
	float PlayerZoneTimer = 0.f;

	/** The visit ends with this outcome once the body is gone (else it goes back to prowling). */
	TOptional<EApexOutcome> PendingOutcome;

	TMap<FName, float> AppetiteSources;
	TMap<FGameplayTag, TMap<FName, float>> Attractions;
	TMap<FName, TArray<FApexZoneLink>> ExtraLinks;
	TSet<FName> PauseReasons;
	TArray<FZoneResolver> ZoneResolvers;
	TArray<FZoneNameResolver> ZoneNameResolvers;
	TFunction<bool(UWorld&, APawn&, FVector&)> AppearResolver;
	TArray<TWeakObjectPtr<UApexLureComponent>> Lures;
	bool bClockBound = false;
};
