#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "MetroTypes.generated.h"

class USoundBase;

/**
 * Data of a metro NETWORK (stations, lines, the track between two stations, trains), shared by
 * every level. Placed actors (AMetroStation, UMetroLineComponent, USplineFollowerComponent) name
 * the entries they stand for by id; actors without an id ignore the network and run as before.
 */

/** One station of the network. */
USTRUCT(BlueprintType)
struct METRO_API FMetroStationDef
{
	GENERATED_BODY()

	/** Network id, also written on the placed AMetroStation (StationId). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station")
	FText Name;

	/** Zone the station stands in: power cuts there darken it, Dispatch missions to that zone
	 *  (and its sub-zones) may ride the metro. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	/** Room of a map (DeckMap plan) that shows this station. Empty = Id. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station")
	FName MapRoomId;

	/** The station sleeps until someone restarts it at its console (AMetroStationConsole): trains
	 *  run through it without stopping. Restarting it is saved. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station")
	bool bStartsDormant = false;

	/** Played by the station's speakers before its own announcements (chime). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station")
	TSoftObjectPtr<USoundBase> ChimeSound;

	/** Played when a train stops here ("Gare centrale."). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station")
	TSoftObjectPtr<USoundBase> ArrivalVoice;
};

/** One line: an ordered list of stations served by the same trains. */
USTRUCT(BlueprintType)
struct METRO_API FMetroLineDef
{
	GENERATED_BODY()

	/** Network id, also written on the placed UMetroLineComponent (LineId). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	FLinearColor Color = FLinearColor(0.9f, 0.55f, 0.1f);

	/** Stations in running order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	TArray<FName> Stations;
};

/** The track between two stations of a line (both ways). */
USTRUCT(BlueprintType)
struct METRO_API FMetroSegmentDef
{
	GENERATED_BODY()

	/** Network id. When it is also the id of a link of a map (DeckMap plan), maps show its state. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Segment")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Segment")
	FName Line;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Segment")
	FName StationA;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Segment")
	FName StationB;

	/** Zone of the tunnel (incidents there cut it, creatures live there). Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Segment", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	/** Ride time in game minutes, for routes and Dispatch. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Segment", meta = (ClampMin = "0.0"))
	float RideMinutes = 2.f;

	/** Closed (switch, gate, main power) until this tag is unlocked: by UnlockBranch, by the bus
	 *  (Event.Metro.UnlockRequested and the settings' Unlock Event Tags, tag in AdditionalTags).
	 *  Empty = open from the start. Saved. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Segment")
	FGameplayTag BranchTag;

	/** Shown on maps and terminals while the branch is closed ("Aiguillage (badge)"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Segment")
	FText LockedHint;
};

/** One train of the network (its placed head actor carries USplineFollowerComponent::TrainId). */
USTRUCT(BlueprintType)
struct METRO_API FMetroTrainDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Train")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Train")
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Train")
	FName Line;

	/** Chance per game hour of breaking down while running (x the settings' multiplier). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Train", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BreakdownChancePerHour = 0.04f;
};

/** Why a station is not served. */
UENUM(BlueprintType)
enum class EMetroStationState : uint8
{
	/** Trains stop here. */
	Open,
	/** Never restarted: trains run through without stopping. */
	Dormant,
	/** No power (bridge): dark, trains run through. */
	Dark,
	/** Closed by a script / bridge for another reason (quarantine, creatures). */
	Closed
};

UENUM(BlueprintType)
enum class EMetroSegmentState : uint8
{
	Open,
	/** Branch not unlocked yet. */
	Locked,
	/** Track damaged: stays closed until repaired (saved). */
	Damaged,
	/** Cut for now (incident, script): reopens when every reason is lifted. */
	Cut
};

/** Live state of a station, as the network sees it. */
USTRUCT(BlueprintType)
struct METRO_API FMetroStationStatus
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Station")
	FName Id;

	UPROPERTY(BlueprintReadOnly, Category = "Station")
	FText Name;

	UPROPERTY(BlueprintReadOnly, Category = "Station")
	FGameplayTag Zone;

	UPROPERTY(BlueprintReadOnly, Category = "Station")
	FName MapRoomId;

	UPROPERTY(BlueprintReadOnly, Category = "Station")
	EMetroStationState State = EMetroStationState::Open;

	UPROPERTY(BlueprintReadOnly, Category = "Station")
	bool bPowered = true;

	/** Restarted at least once (or never dormant). */
	UPROPERTY(BlueprintReadOnly, Category = "Station")
	bool bRestored = true;

	bool IsOpen() const { return State == EMetroStationState::Open; }
};

USTRUCT(BlueprintType)
struct METRO_API FMetroSegmentStatus
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Segment")
	FName Id;

	UPROPERTY(BlueprintReadOnly, Category = "Segment")
	FName Line;

	UPROPERTY(BlueprintReadOnly, Category = "Segment")
	FName StationA;

	UPROPERTY(BlueprintReadOnly, Category = "Segment")
	FName StationB;

	UPROPERTY(BlueprintReadOnly, Category = "Segment")
	FGameplayTag Zone;

	UPROPERTY(BlueprintReadOnly, Category = "Segment")
	EMetroSegmentState State = EMetroSegmentState::Open;

	/** Why it is cut (names given to CutSegment). */
	UPROPERTY(BlueprintReadOnly, Category = "Segment")
	TArray<FName> CutReasons;

	UPROPERTY(BlueprintReadOnly, Category = "Segment")
	FText LockedHint;

	bool IsOpen() const { return State == EMetroSegmentState::Open; }
};

USTRUCT(BlueprintType)
struct METRO_API FMetroTrainStatus
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Train")
	FName Id;

	UPROPERTY(BlueprintReadOnly, Category = "Train")
	FText Name;

	UPROPERTY(BlueprintReadOnly, Category = "Train")
	FName Line;

	UPROPERTY(BlueprintReadOnly, Category = "Train")
	bool bBrokenDown = false;

	/** Where it broke down (the segment it was on, else none). */
	UPROPERTY(BlueprintReadOnly, Category = "Train")
	FName BrokenOnSegment;

	/** 0..1, kept between two repair sessions. */
	UPROPERTY(BlueprintReadOnly, Category = "Train")
	float RepairProgress01 = 0.f;

	/** A placed head actor is running it in a loaded level. */
	UPROPERTY(BlueprintReadOnly, Category = "Train")
	bool bLoaded = false;
};

/** A route found on the network. */
USTRUCT(BlueprintType)
struct METRO_API FMetroRoute
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Route")
	bool bFound = false;

	/** Stations from start to end, both included. */
	UPROPERTY(BlueprintReadOnly, Category = "Route")
	TArray<FName> Stations;

	UPROPERTY(BlueprintReadOnly, Category = "Route")
	TArray<FName> Segments;

	/** Ride time, game minutes (changes of line not counted). */
	UPROPERTY(BlueprintReadOnly, Category = "Route")
	float RideMinutes = 0.f;
};

/** Something said on the station speakers. */
USTRUCT(BlueprintType)
struct METRO_API FMetroAnnouncement
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Announcement")
	FText Text;

	/** Where it is heard: these stations only. Empty with no Line = the whole network. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Announcement")
	TArray<FName> Stations;

	/** Every station of this line (adds to Stations). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Announcement")
	FName Line;

	/** Recorded voice. Empty = chime + text only (boards, subtitles). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Announcement")
	TSoftObjectPtr<USoundBase> Voice;

	/** Why (Metro.Announcement.Service, .Incident, .Arrival...): boards may filter. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Announcement")
	FGameplayTag Kind;

	/** True if heard at Station (with its line). */
	bool ConcernsStation(FName Station, const TArray<FName>& StationsOfLine) const
	{
		if (Stations.Num() == 0 && Line.IsNone())
		{
			return true;
		}
		return Stations.Contains(Station) || (!Line.IsNone() && StationsOfLine.Contains(Station));
	}
};

/** What a save keeps of the network. */
USTRUCT()
struct METRO_API FMetroNetworkSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FName> RestoredStations;

	UPROPERTY()
	TArray<FGameplayTag> UnlockedBranches;

	UPROPERTY()
	TArray<FName> DamagedSegments;

	UPROPERTY()
	TArray<FName> BrokenTrains;

	UPROPERTY()
	TArray<FName> BrokenTrainSegments;

	UPROPERTY()
	TArray<float> BrokenTrainProgress;

	UPROPERTY()
	int32 RandomSeed = 0;
};
