#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "MetroTypes.h"
#include "MetroNetworkSubsystem.generated.h"

class AMetroStation;
class UMetroNetworkDefinition;
class USplineFollowerComponent;
struct FEventContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMetroNetworkIdChanged, FName, Id);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMetroAnnouncement, const FMetroAnnouncement&, Announcement);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMetroBranchUnlocked, FGameplayTag, BranchTag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMetroNetworkEvent);

/**
 * The metro NETWORK of the whole game, above the placed lines (lives on the game instance, saved).
 *
 * - Stations: Open (trains stop), Dormant (never restarted: restart it at its console, saved),
 *   Dark (no power: a bridge says so with SetStationPowered), Closed (CloseStation, for a reason).
 *   Trains run through a station that is not open, unless the track after it is closed: then they
 *   stop there anyway (forced terminus, doors open in the dark).
 * - Tracks between two stations (segments): Locked (branch not unlocked yet, saved), Damaged
 *   (stays closed until repaired, saved), Cut (for now, one or more reasons: an incident bridge,
 *   a script). A train never leaves a station towards a closed track: it waits there.
 * - Trains: break down by themselves now and then (chance per game hour), anywhere on their
 *   line; a loaded train stops dead in the tunnel. Repaired on site (UMetroServicePanelComponent
 *   on the train), by RepairTrain (a Dispatch team through a bridge) or Event.Metro.RepairRequested.
 * - Routes over the open network (FindRoute) for maps, terminals and the Dispatch.
 * - Announcements on the station speakers (Announce), automatic ones for every change.
 * Events on the bus: see MetroTags.h. Console: metro.list, metro.restore, metro.power, metro.cut,
 * metro.uncut, metro.damage, metro.repair, metro.break, metro.unlock, metro.route, metro.announce.
 * Without a network (Project Settings > Game > Metro), every query answers "open": placed lines
 * run as before.
 */
UCLASS()
class METRO_API UMetroNetworkSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static UMetroNetworkSubsystem* Get(const UObject* WorldContextObject);

	// --- Network ------------------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Metro|Network")
	UMetroNetworkDefinition* GetNetwork() const { return Network; }

	/** Replaces the network of the settings (tests, another game mode). Keeps what is saved. */
	UFUNCTION(BlueprintCallable, Category = "Metro|Network")
	void SetNetwork(UMetroNetworkDefinition* InNetwork);

	/** New game: every station back to its start state, branches locked, nothing broken. */
	UFUNCTION(BlueprintCallable, Category = "Metro|Network")
	void ResetNetwork();

	/** Something changed (any station, track or train): maps and boards rebuild. */
	UPROPERTY(BlueprintAssignable, Category = "Metro|Network")
	FOnMetroNetworkEvent OnNetworkChanged;

	/** A save was loaded. */
	UPROPERTY(BlueprintAssignable, Category = "Metro|Network")
	FOnMetroNetworkEvent OnNetworkRestored;

	// --- Stations -----------------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Metro|Stations")
	TArray<FMetroStationStatus> GetStations() const;

	UFUNCTION(BlueprintPure, Category = "Metro|Stations")
	bool GetStationStatus(FName StationId, FMetroStationStatus& OutStatus) const;

	/** Trains stop there. Unknown id or no network = true. */
	UFUNCTION(BlueprintPure, Category = "Metro|Stations")
	bool IsStationOpen(FName StationId) const;

	UFUNCTION(BlueprintPure, Category = "Metro|Stations")
	FText GetStationName(FName StationId) const;

	/** Restarts a dormant station for good (saved). False if unknown, already restored, or without
	 *  power (OutReason says why, for the console's screen). */
	UFUNCTION(BlueprintCallable, Category = "Metro|Stations")
	bool RestoreStation(FName StationId, AActor* Instigator, FText& OutReason);

	/** Power of a station, given by a bridge (not saved: bridges give it again). */
	UFUNCTION(BlueprintCallable, Category = "Metro|Stations")
	void SetStationPowered(FName StationId, bool bPowered);

	UFUNCTION(BlueprintCallable, Category = "Metro|Stations")
	void CloseStation(FName StationId, FName Reason);

	UFUNCTION(BlueprintCallable, Category = "Metro|Stations")
	void ReopenStation(FName StationId, FName Reason);

	/** The station that serves Zone: the one whose zone is Zone or its closest parent. None if none. */
	UFUNCTION(BlueprintPure, Category = "Metro|Stations")
	FName FindStationForZone(FGameplayTag Zone) const;

	UPROPERTY(BlueprintAssignable, Category = "Metro|Stations")
	FOnMetroNetworkIdChanged OnStationChanged;

	// --- Tracks -------------------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Metro|Tracks")
	TArray<FMetroSegmentStatus> GetSegments() const;

	UFUNCTION(BlueprintPure, Category = "Metro|Tracks")
	bool GetSegmentStatus(FName SegmentId, FMetroSegmentStatus& OutStatus) const;

	UFUNCTION(BlueprintPure, Category = "Metro|Tracks")
	bool IsSegmentOpen(FName SegmentId) const;

	/** The track of Line between stations A and B is open. True when the network does not know
	 *  that track (a loop's return track, a line outside the network). */
	UFUNCTION(BlueprintPure, Category = "Metro|Tracks")
	bool IsTrackOpen(FName LineId, FName StationA, FName StationB) const;

	/** The segment of Line between A and B, None if none. */
	UFUNCTION(BlueprintPure, Category = "Metro|Tracks")
	FName FindSegmentBetween(FName LineId, FName StationA, FName StationB) const;

	/** "Station A - Station B". */
	UFUNCTION(BlueprintPure, Category = "Metro|Tracks")
	FText GetSegmentName(FName SegmentId) const;

	/** Cuts (or lifts the cut of) a track for Reason. The track opens when every reason is lifted. */
	UFUNCTION(BlueprintCallable, Category = "Metro|Tracks")
	void SetSegmentCut(FName SegmentId, FName Reason, bool bCut);

	/** Lifts Reason from every track (a bridge recomputing its cuts). */
	UFUNCTION(BlueprintCallable, Category = "Metro|Tracks")
	void ClearCutReason(FName Reason);

	/** Debris, a twisted rail: closed until RepairSegment (saved). */
	UFUNCTION(BlueprintCallable, Category = "Metro|Tracks")
	void DamageSegment(FName SegmentId);

	UFUNCTION(BlueprintCallable, Category = "Metro|Tracks")
	bool RepairSegment(FName SegmentId);

	UFUNCTION(BlueprintCallable, Category = "Metro|Tracks")
	bool UnlockBranch(FGameplayTag BranchTag);

	UFUNCTION(BlueprintPure, Category = "Metro|Tracks")
	bool IsBranchUnlocked(FGameplayTag BranchTag) const;

	UPROPERTY(BlueprintAssignable, Category = "Metro|Tracks")
	FOnMetroNetworkIdChanged OnSegmentChanged;

	UPROPERTY(BlueprintAssignable, Category = "Metro|Tracks")
	FOnMetroBranchUnlocked OnBranchUnlocked;

	// --- Trains -------------------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Metro|Trains")
	TArray<FMetroTrainStatus> GetTrains() const;

	UFUNCTION(BlueprintPure, Category = "Metro|Trains")
	bool GetTrainStatus(FName TrainId, FMetroTrainStatus& OutStatus) const;

	UFUNCTION(BlueprintPure, Category = "Metro|Trains")
	bool IsTrainBrokenDown(FName TrainId) const;

	/** Breaks a train down. SegmentId None = where it is (loaded) or a random track of its line. */
	UFUNCTION(BlueprintCallable, Category = "Metro|Trains")
	bool BreakDownTrain(FName TrainId, FName SegmentId = NAME_None);

	/** Repairs it at once (Dispatch team, script, console). */
	UFUNCTION(BlueprintCallable, Category = "Metro|Trains")
	bool RepairTrain(FName TrainId, AActor* Instigator = nullptr);

	/** On-site repair: adds progress (0..1). Repaired at 1. Returns the new progress. */
	UFUNCTION(BlueprintCallable, Category = "Metro|Trains")
	float AddRepairProgress(FName TrainId, float Delta01, AActor* Instigator);

	/** Placed trains with a TrainId register themselves (USplineFollowerComponent). */
	void RegisterTrain(USplineFollowerComponent* Train);
	void UnregisterTrain(USplineFollowerComponent* Train);

	/** The loaded head of TrainId, or null. */
	UFUNCTION(BlueprintPure, Category = "Metro|Trains")
	USplineFollowerComponent* FindLoadedTrain(FName TrainId) const;

	UPROPERTY(BlueprintAssignable, Category = "Metro|Trains")
	FOnMetroNetworkIdChanged OnTrainChanged;

	// --- Routes -------------------------------------------------------------------------------

	/** Shortest ride from one station to another over open tracks. The start and end stations must
	 *  be open; stations in between may be closed (trains run through them). */
	UFUNCTION(BlueprintPure, Category = "Metro|Routes")
	FMetroRoute FindRoute(FName FromStation, FName ToStation) const;

	/** Route from the station serving FromZone to the one serving ToZone. */
	UFUNCTION(BlueprintPure, Category = "Metro|Routes")
	FMetroRoute FindRouteBetweenZones(FGameplayTag FromZone, FGameplayTag ToZone) const;

	// --- Announcements ------------------------------------------------------------------------

	/** Says something on the speakers of the stations it concerns (and publishes it on the bus). */
	UFUNCTION(BlueprintCallable, Category = "Metro|Announcements")
	void Announce(const FMetroAnnouncement& Announcement);

	UPROPERTY(BlueprintAssignable, Category = "Metro|Announcements")
	FOnMetroAnnouncement OnAnnouncement;

	/** "{Line}: {Station}." on that platform, with the station's arrival voice (settings). */
	UFUNCTION(BlueprintCallable, Category = "Metro|Announcements")
	void AnnounceArrival(FName LineId, FName StationId);

	/** Stations of a line, in order (empty if unknown). */
	UFUNCTION(BlueprintPure, Category = "Metro|Network")
	TArray<FName> GetStationsOfLine(FName LineId) const;

	/** Placed stations register themselves (they hear announcements and state changes). */
	void RegisterStation(AMetroStation* Station);
	void UnregisterStation(AMetroStation* Station);

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	struct FStationRuntime
	{
		bool bRestored = true;
		bool bPowered = true;
		TSet<FName> CloseReasons;
		EMetroStationState State = EMetroStationState::Open;
	};

	struct FSegmentRuntime
	{
		bool bDamaged = false;
		TSet<FName> CutReasons;
		EMetroSegmentState State = EMetroSegmentState::Open;
	};

	struct FTrainRuntime
	{
		bool bBrokenDown = false;
		FName BrokenOnSegment;
		float RepairProgress01 = 0.f;
	};

	UPROPERTY(Transient)
	TObjectPtr<UMetroNetworkDefinition> Network;

	TMap<FName, FStationRuntime> StationStates;
	TMap<FName, FSegmentRuntime> SegmentStates;
	TMap<FName, FTrainRuntime> TrainStates;
	TSet<FGameplayTag> UnlockedBranches;
	TMap<FName, TWeakObjectPtr<USplineFollowerComponent>> LoadedTrains;
	TArray<TWeakObjectPtr<AMetroStation>> LoadedStations;
	int32 RandomSeed = 0;
	int32 RandomCounter = 0;
	TArray<TPair<FGameplayTag, FDelegateHandle>> BusHandles;
	/** Changes made while restoring a save are not announced. */
	bool bQuiet = false;

	void BuildRuntime();
	void ListenToBus();
	void StopListening();
	void HandleBusEvent(const FEventContext& Context);

	UFUNCTION()
	void HandleHourChanged(int32 NewHour, int32 Day);

	/** Recomputes a station's state; announces and notifies when it changed. */
	void RefreshStation(FName StationId, bool bAnnounce = true);
	void RefreshSegment(FName SegmentId, bool bAnnounce = true);
	void NotifyTrain(FName TrainId);
	void NotifyLiveStations(FName StationId) const;
	void PushTrainStateToActor(FName TrainId) const;

	FMetroStationStatus MakeStationStatus(const FMetroStationDef& Def) const;
	FMetroSegmentStatus MakeSegmentStatus(const FMetroSegmentDef& Def) const;
	FMetroTrainStatus MakeTrainStatus(const FMetroTrainDef& Def) const;

	/** Automatic announcement (settings) with a game text. */
	void AnnounceText(const FText& Text, const TArray<FName>& Stations, FName Line, FGameplayTag Kind);
	void Publish(FGameplayTag EventTag, FName Name, float Magnitude, FGameplayTag Extra = FGameplayTag(), AActor* Sender = nullptr) const;
	FRandomStream NextRandom();
};
