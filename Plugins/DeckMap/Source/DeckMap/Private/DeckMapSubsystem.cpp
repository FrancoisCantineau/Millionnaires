#include "DeckMapSubsystem.h"

#include "DeckMapDefinition.h"
#include "DeckMapTargetComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

UDeckMapSubsystem* UDeckMapSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UDeckMapSubsystem>() : nullptr;
}

bool UDeckMapSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// Editor preview worlds too, so the widget shows something in the UMG designer.
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE || WorldType == EWorldType::EditorPreview;
}

// ---------------------------------------------------------------------------------------------
// Markers

void UDeckMapSubsystem::SetMarkers(FName Source, const TArray<FDeckMapMarker>& Markers)
{
	TArray<FDeckMapMarker>& List = MarkersBySource.FindOrAdd(Source);
	List = Markers;
	for (FDeckMapMarker& Marker : List)
	{
		Marker.Source = Source;
	}
	++Revision;
}

void UDeckMapSubsystem::SetMarker(FName Source, const FDeckMapMarker& Marker)
{
	TArray<FDeckMapMarker>& List = MarkersBySource.FindOrAdd(Source);
	FDeckMapMarker Copy = Marker;
	Copy.Source = Source;
	const int32 Index = List.IndexOfByPredicate([&Marker](const FDeckMapMarker& M) { return M.Id == Marker.Id; });
	if (Index != INDEX_NONE)
	{
		List[Index] = Copy;
	}
	else
	{
		List.Add(Copy);
	}
	++Revision;
}

void UDeckMapSubsystem::RemoveMarker(FName Source, FName MarkerId)
{
	if (TArray<FDeckMapMarker>* List = MarkersBySource.Find(Source))
	{
		List->RemoveAll([MarkerId](const FDeckMapMarker& M) { return M.Id == MarkerId; });
		++Revision;
	}
}

void UDeckMapSubsystem::ClearMarkers(FName Source)
{
	if (MarkersBySource.Remove(Source) > 0)
	{
		++Revision;
	}
}

TArray<FDeckMapMarker> UDeckMapSubsystem::GetAllMarkers() const
{
	TArray<FDeckMapMarker> Result;
	for (const TPair<FName, TArray<FDeckMapMarker>>& Pair : MarkersBySource)
	{
		Result.Append(Pair.Value);
	}
	for (const TWeakObjectPtr<UDeckMapTargetComponent>& Weak : Targets)
	{
		const UDeckMapTargetComponent* Target = Weak.Get();
		if (Target && Target->bVisibleOnMap)
		{
			Result.Add(Target->MakeMarker());
		}
	}
	Result.StableSort([](const FDeckMapMarker& A, const FDeckMapMarker& B) { return A.Priority > B.Priority; });
	return Result;
}

void UDeckMapSubsystem::RegisterTarget(UDeckMapTargetComponent* Target)
{
	if (Target)
	{
		Targets.AddUnique(Target);
		++Revision;
	}
}

void UDeckMapSubsystem::UnregisterTarget(UDeckMapTargetComponent* Target)
{
	Targets.RemoveAll([Target](const TWeakObjectPtr<UDeckMapTargetComponent>& W) { return !W.IsValid() || W.Get() == Target; });
	++Revision;
}

// ---------------------------------------------------------------------------------------------
// Zone states

void UDeckMapSubsystem::SetZoneState(FName Source, FGameplayTag Zone, const FDeckMapZoneState& State)
{
	if (Zone.IsValid())
	{
		ZoneStates.FindOrAdd(Source).Add(Zone, State);
		++Revision;
	}
}

void UDeckMapSubsystem::ClearZoneState(FName Source, FGameplayTag Zone)
{
	if (TMap<FGameplayTag, FDeckMapZoneState>* States = ZoneStates.Find(Source))
	{
		States->Remove(Zone);
		++Revision;
	}
}

void UDeckMapSubsystem::ClearZoneStates(FName Source)
{
	if (ZoneStates.Remove(Source) > 0)
	{
		++Revision;
	}
}

FDeckMapZoneState UDeckMapSubsystem::GetRoomState(const UDeckMapDefinition& Map, FName RoomId) const
{
	FDeckMapZoneState Result;
	int32 DeckIndex = INDEX_NONE;
	const FDeckMapRoom* Room = Map.FindRoom(RoomId, &DeckIndex);
	if (!Room)
	{
		return Result;
	}
	for (const TPair<FName, TMap<FGameplayTag, FDeckMapZoneState>>& SourcePair : ZoneStates)
	{
		for (const TPair<FGameplayTag, FDeckMapZoneState>& ZonePair : SourcePair.Value)
		{
			if (Map.RoomMatchesZone(*Room, DeckIndex, ZonePair.Key))
			{
				Result.MergeFrom(ZonePair.Value);
			}
		}
	}
	return Result;
}

FDeckMapZoneState UDeckMapSubsystem::GetRoomStateBP(UDeckMapDefinition* Map, FName RoomId) const
{
	return Map ? GetRoomState(*Map, RoomId) : FDeckMapZoneState();
}

// ---------------------------------------------------------------------------------------------
// Discovery

void UDeckMapSubsystem::RevealRoom(FName RoomId)
{
	RevealedRooms.Add(RoomId);
	++Revision;
}

void UDeckMapSubsystem::RevealMark(FName MarkId)
{
	RevealedMarks.Add(MarkId);
	++Revision;
}

void UDeckMapSubsystem::SetLinkOpen(FName LinkId, bool bOpen)
{
	if (bOpen)
	{
		OpenedLinks.Add(LinkId);
	}
	else
	{
		OpenedLinks.Remove(LinkId);
	}
	++Revision;
}

void UDeckMapSubsystem::SetLinkBlocked(FName LinkId, bool bBlocked)
{
	if (bBlocked)
	{
		BlockedLinks.Add(LinkId);
	}
	else
	{
		BlockedLinks.Remove(LinkId);
	}
	++Revision;
}

void UDeckMapSubsystem::SetLinkBothWays(FName LinkId, bool bBothWays)
{
	if (LinkId.IsNone() || BothWaysLinks.Contains(LinkId) == bBothWays)
	{
		return;
	}
	if (bBothWays)
	{
		BothWaysLinks.Add(LinkId);
	}
	else
	{
		BothWaysLinks.Remove(LinkId);
	}
	++Revision;
}

bool UDeckMapSubsystem::IsLinkUsable(const UDeckMapDefinition& Map, const FDeckMapLink& Link) const
{
	if (BlockedLinks.Contains(Link.Id))
	{
		return false;
	}
	if (Map.ClosedLinkKinds.Contains(Link.Kind) && !OpenedLinks.Contains(Link.Id))
	{
		return false;
	}
	// A hidden room is not a way until found.
	const FDeckMapRoom* A = Map.FindRoom(Link.From);
	const FDeckMapRoom* B = Map.FindRoom(Link.To);
	if ((A && A->bHiddenUntilRevealed && !RevealedRooms.Contains(A->Id)) || (B && B->bHiddenUntilRevealed && !RevealedRooms.Contains(B->Id)))
	{
		return false;
	}
	return true;
}

bool UDeckMapSubsystem::IsLinkVisible(const UDeckMapDefinition& Map, const FDeckMapLink& Link) const
{
	if (Map.HiddenLinkKinds.Contains(Link.Kind) && !OpenedLinks.Contains(Link.Id))
	{
		return false;
	}
	const FDeckMapRoom* A = Map.FindRoom(Link.From);
	const FDeckMapRoom* B = Map.FindRoom(Link.To);
	return !((A && A->bHiddenUntilRevealed && !RevealedRooms.Contains(A->Id)) || (B && B->bHiddenUntilRevealed && !RevealedRooms.Contains(B->Id)));
}

// ---------------------------------------------------------------------------------------------
// Route

void UDeckMapSubsystem::SetRouteTarget(FName Source, const FDeckMapRouteTarget& Target)
{
	RouteTargets.Add(Source, Target);
	++Revision;
}

void UDeckMapSubsystem::ClearRouteTarget(FName Source)
{
	if (RouteTargets.Remove(Source) > 0)
	{
		++Revision;
	}
}

bool UDeckMapSubsystem::GetRouteTarget(FDeckMapRouteTarget& OutTarget) const
{
	bool bFound = false;
	for (const TPair<FName, FDeckMapRouteTarget>& Pair : RouteTargets)
	{
		if (!bFound || Pair.Value.Priority > OutTarget.Priority)
		{
			OutTarget = Pair.Value;
			bFound = true;
		}
	}
	for (const TWeakObjectPtr<UDeckMapTargetComponent>& Weak : Targets)
	{
		const UDeckMapTargetComponent* Target = Weak.Get();
		if (Target && Target->bIsRouteTarget && Target->bVisibleOnMap && (!bFound || Target->RoutePriority > OutTarget.Priority))
		{
			const FDeckMapMarker Marker = Target->MakeMarker();
			OutTarget.Anchor = Marker.Anchor;
			OutTarget.Label = Marker.Label;
			OutTarget.Priority = Target->RoutePriority;
			bFound = true;
		}
	}
	return bFound;
}

TArray<FName> UDeckMapSubsystem::ComputeRouteIds(const UDeckMapDefinition& Map) const
{
	FDeckMapRouteTarget Target;
	if (!GetRouteTarget(Target))
	{
		return {};
	}

	FName ToRoom;
	int32 ToDeck = INDEX_NONE;
	FVector2D ToPoint;
	if (!Map.ResolveAnchor(Target.Anchor, ToRoom, ToDeck, ToPoint))
	{
		return {};
	}

	const FName FromRoom = GetPlayerRoom(const_cast<UDeckMapDefinition*>(&Map));
	if (FromRoom.IsNone())
	{
		return {};
	}

	return Map.FindRoute(FromRoom, ToRoom,
		[this, &Map](const FDeckMapLink& Link) { return IsLinkUsable(Map, Link); },
		[this, &Map](FName RoomId) { return !GetRoomState(Map, RoomId).bBlocked; },
		[this](const FDeckMapLink& Link) { return !Link.bOneWay || IsLinkBothWays(Link.Id); });
}

TArray<FDeckMapRoomRef> UDeckMapSubsystem::ComputeRoute(UDeckMapDefinition* Map) const
{
	TArray<FDeckMapRoomRef> Result;
	if (!Map)
	{
		return Result;
	}
	for (const FName& Id : ComputeRouteIds(*Map))
	{
		FDeckMapRoomRef Ref;
		if (Map->GetRoomRef(Id, Ref))
		{
			Result.Add(Ref);
		}
	}
	return Result;
}

// ---------------------------------------------------------------------------------------------
// Player

bool UDeckMapSubsystem::GetPlayerPose(FVector& OutLocation, float& OutYaw) const
{
	const AActor* Actor = TrackedActor.Get();
	if (!Actor)
	{
		const UWorld* World = GetWorld();
		const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		Actor = PC ? PC->GetPawn() : nullptr;
		if (PC && Actor)
		{
			OutLocation = Actor->GetActorLocation();
			OutYaw = static_cast<float>(PC->GetControlRotation().Yaw);
			return true;
		}
	}
	if (!Actor)
	{
		return false;
	}
	OutLocation = Actor->GetActorLocation();
	OutYaw = static_cast<float>(Actor->GetActorRotation().Yaw);
	return true;
}

FName UDeckMapSubsystem::GetPlayerRoom(UDeckMapDefinition* Map) const
{
	FVector Location;
	float Yaw = 0.f;
	if (!Map || !GetPlayerPose(Location, Yaw))
	{
		return NAME_None;
	}

	FVector2D Plan;
	float Height = 0.f;
	if (Map->WorldToPlan(Location, Plan, Height))
	{
		// Feet, not the capsule centre: about 1 m below the actor.
		return Map->FindRoomAt(Plan, Map->FindDeckAtHeight(Height - 1.f));
	}

	// Overview without world mapping: the room whose detail map holds the player.
	for (const FDeckMapDeck& Deck : Map->Decks)
	{
		for (const FDeckMapRoom& Room : Deck.Rooms)
		{
			UDeckMapDefinition* Detail = Room.DetailMap.Get();
			if (Detail && Detail != Map && Detail->bHasWorldMapping && Detail->WorldToPlan(Location, Plan, Height)
				&& !Detail->FindRoomAt(Plan, Detail->FindDeckAtHeight(Height - 1.f)).IsNone())
			{
				return Room.Id;
			}
		}
	}
	return NAME_None;
}

// ---------------------------------------------------------------------------------------------
// Clicks

void UDeckMapSubsystem::NotifyMarkerClicked(const FDeckMapMarker& Marker)
{
	OnMarkerClicked.Broadcast(Marker);
}

void UDeckMapSubsystem::NotifyRoomClicked(UDeckMapDefinition* Map, const FDeckMapRoomRef& Room)
{
	OnRoomClicked.Broadcast(Map, Room);
}
