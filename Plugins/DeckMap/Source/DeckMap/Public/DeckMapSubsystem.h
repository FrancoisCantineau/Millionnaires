#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "DeckMapTypes.h"
#include "DeckMapSubsystem.generated.h"

class UDeckMapDefinition;
class UDeckMapTargetComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDeckMapMarkerClickedEvent, const FDeckMapMarker&, Marker);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDeckMapRoomClickedEvent, UDeckMapDefinition*, Map, const FDeckMapRoomRef&, Room);

/**
 * What the maps of this world show on top of their plan. Anything can push here without knowing
 * the map widgets: bridge plugins push markers (a Dispatch team, a mission objective), zone states
 * (power cut, alert) and route targets; actors carry a UDeckMapTargetComponent. Every map widget
 * reads it each frame, and reports clicks back through OnMarkerClicked / OnRoomClicked so the
 * owner of the marker reacts (the Dispatch bridge opens the offer).
 */
UCLASS()
class DECKMAP_API UDeckMapSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UDeckMapSubsystem* Get(const UObject* WorldContextObject);

	// ---------------------------------------------------------------------------------------
	// Markers

	/** Replaces every marker of Source. */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void SetMarkers(FName Source, const TArray<FDeckMapMarker>& Markers);

	/** Adds or replaces one marker (same Id) of Source. */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void SetMarker(FName Source, const FDeckMapMarker& Marker);

	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void RemoveMarker(FName Source, FName MarkerId);

	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void ClearMarkers(FName Source);

	/** Every marker (pushed ones and target components), highest priority first. */
	UFUNCTION(BlueprintPure, Category = "Deck Map")
	TArray<FDeckMapMarker> GetAllMarkers() const;

	void RegisterTarget(UDeckMapTargetComponent* Target);
	void UnregisterTarget(UDeckMapTargetComponent* Target);

	// ---------------------------------------------------------------------------------------
	// Zone states

	UFUNCTION(BlueprintCallable, Category = "Deck Map", meta = (Categories = "Zone"))
	void SetZoneState(FName Source, FGameplayTag Zone, const FDeckMapZoneState& State);

	UFUNCTION(BlueprintCallable, Category = "Deck Map", meta = (Categories = "Zone"))
	void ClearZoneState(FName Source, FGameplayTag Zone);

	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void ClearZoneStates(FName Source);

	/** Every state of every source, by zone. */
	const TMap<FName, TMap<FGameplayTag, FDeckMapZoneState>>& GetZoneStates() const { return ZoneStates; }

	/** Merged state of the zones a room stands for (see UDeckMapDefinition::RoomMatchesZone). */
	FDeckMapZoneState GetRoomState(const UDeckMapDefinition& Map, FName RoomId) const;

	UFUNCTION(BlueprintPure, Category = "Deck Map")
	FDeckMapZoneState GetRoomStateBP(UDeckMapDefinition* Map, FName RoomId) const;

	// ---------------------------------------------------------------------------------------
	// Discovery (secret rooms, links, plan marks)

	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void RevealRoom(FName RoomId);

	UFUNCTION(BlueprintPure, Category = "Deck Map")
	bool IsRoomRevealed(FName RoomId) const { return RevealedRooms.Contains(RoomId); }

	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void RevealMark(FName MarkId);

	UFUNCTION(BlueprintPure, Category = "Deck Map")
	bool IsMarkRevealed(FName MarkId) const { return RevealedMarks.Contains(MarkId); }

	/** Opens (or closes) a link of a closed kind (a door unlocked, a shortcut found). */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void SetLinkOpen(FName LinkId, bool bOpen);

	UFUNCTION(BlueprintPure, Category = "Deck Map")
	bool IsLinkOpen(FName LinkId) const { return OpenedLinks.Contains(LinkId); }

	/** Closes a link whatever its kind (a door jammed). */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void SetLinkBlocked(FName LinkId, bool bBlocked);

	UFUNCTION(BlueprintPure, Category = "Deck Map")
	bool IsLinkBlocked(FName LinkId) const { return BlockedLinks.Contains(LinkId); }

	/** The link is taken both ways, even if the plan says it opens from one side (a door barred on one
	 *  side, now open for good). */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void SetLinkBothWays(FName LinkId, bool bBothWays);

	UFUNCTION(BlueprintPure, Category = "Deck Map")
	bool IsLinkBothWays(FName LinkId) const { return BothWaysLinks.Contains(LinkId); }

	/** Can the route take this link on this map? */
	bool IsLinkUsable(const UDeckMapDefinition& Map, const struct FDeckMapLink& Link) const;

	/** Is the link drawn on this map? */
	bool IsLinkVisible(const UDeckMapDefinition& Map, const struct FDeckMapLink& Link) const;

	// ---------------------------------------------------------------------------------------
	// Route

	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void SetRouteTarget(FName Source, const FDeckMapRouteTarget& Target);

	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void ClearRouteTarget(FName Source);

	/** Highest priority target (target components with bIsRouteTarget included). */
	UFUNCTION(BlueprintPure, Category = "Deck Map")
	bool GetRouteTarget(FDeckMapRouteTarget& OutTarget) const;

	/** Rooms from the player's room to the route target on this map. Empty if none. */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	TArray<FDeckMapRoomRef> ComputeRoute(UDeckMapDefinition* Map) const;

	TArray<FName> ComputeRouteIds(const UDeckMapDefinition& Map) const;

	// ---------------------------------------------------------------------------------------
	// Player

	/** The actor shown as "you" (default: the first local player's pawn). */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void SetTrackedActor(AActor* Actor) { TrackedActor = Actor; }

	/** World position and yaw of the tracked actor. False if none. */
	bool GetPlayerPose(FVector& OutLocation, float& OutYaw) const;

	/** Room of the player on this map. NAME_None if not on it. */
	UFUNCTION(BlueprintPure, Category = "Deck Map")
	FName GetPlayerRoom(UDeckMapDefinition* Map) const;

	// ---------------------------------------------------------------------------------------
	// Clicks (called by the widgets)

	UPROPERTY(BlueprintAssignable, Category = "Deck Map")
	FDeckMapMarkerClickedEvent OnMarkerClicked;

	UPROPERTY(BlueprintAssignable, Category = "Deck Map")
	FDeckMapRoomClickedEvent OnRoomClicked;

	void NotifyMarkerClicked(const FDeckMapMarker& Marker);
	void NotifyRoomClicked(UDeckMapDefinition* Map, const FDeckMapRoomRef& Room);

	/** Bumped on every change pushed (widgets may cache on it). */
	uint32 GetRevision() const { return Revision; }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	TMap<FName, TArray<FDeckMapMarker>> MarkersBySource;
	TMap<FName, TMap<FGameplayTag, FDeckMapZoneState>> ZoneStates;
	TMap<FName, FDeckMapRouteTarget> RouteTargets;
	TArray<TWeakObjectPtr<UDeckMapTargetComponent>> Targets;
	TSet<FName> RevealedRooms;
	TSet<FName> RevealedMarks;
	TSet<FName> OpenedLinks;
	TSet<FName> BlockedLinks;
	TSet<FName> BothWaysLinks;
	TWeakObjectPtr<AActor> TrackedActor;
	uint32 Revision = 0;
};
