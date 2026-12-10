// SDeckMapView: markers, selection, mouse input.
#include "SDeckMapView.h"
#include "SDeckMapViewPrivate.h"

#include "DeckMapDefinition.h"
#include "DeckMapSubsystem.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

// =============================================================================================
// Data helpers

TArray<FDeckMapMarker> SDeckMapView::GetVisibleMarkers() const
{
	TArray<FDeckMapMarker> Result;
	const UDeckMapSubsystem* Sub = Subsystem.Get();
	const UDeckMapDefinition* M = Map.Get();
	if (!Sub || !M)
	{
		return Result;
	}
	for (const FDeckMapMarker& Marker : Sub->GetAllMarkers())
	{
		if (HiddenSources.Contains(Marker.Source))
		{
			continue;
		}
		FName Room;
		int32 Deck = INDEX_NONE;
		FVector2D Plan;
		if (M->ResolveAnchor(Marker.Anchor, Room, Deck, Plan))
		{
			Result.Add(Marker);
		}
	}
	return Result;
}

TArray<FDeckMapMarker> SDeckMapView::GetMarkersInRoom(FName RoomId) const
{
	TArray<FDeckMapMarker> Result;
	const UDeckMapDefinition* M = Map.Get();
	if (!M || RoomId.IsNone())
	{
		return Result;
	}
	for (const FDeckMapMarker& Marker : GetVisibleMarkers())
	{
		FName Room;
		int32 Deck = INDEX_NONE;
		FVector2D Plan;
		if (M->ResolveAnchor(Marker.Anchor, Room, Deck, Plan) && Room == RoomId)
		{
			Result.Add(Marker);
		}
	}
	return Result;
}

bool SDeckMapView::GetPlayerOnMap(FVector2D& OutPlan, int32& OutDeck, float& OutYaw) const
{
	const UDeckMapSubsystem* Sub = Subsystem.Get();
	UDeckMapDefinition* M = Map.Get();
	FVector Location;
	if (!Sub || !M || !Sub->GetPlayerPose(Location, OutYaw))
	{
		return false;
	}
	float Height = 0.f;
	if (M->WorldToPlan(Location, OutPlan, Height))
	{
		OutDeck = M->FindDeckAtHeight(Height - 1.f);
		return !M->FindRoomAt(OutPlan, OutDeck).IsNone();
	}
	// Overview: stand in the room whose detail map holds the player.
	const FName Room = Sub->GetPlayerRoom(M);
	if (const FDeckMapRoom* R = M->FindRoom(Room, &OutDeck))
	{
		OutPlan = M->GetRoomAnchor(*R);
		return true;
	}
	return false;
}

// =============================================================================================
// Selection

void SDeckMapView::Notify(FName OldSelection)
{
	if (OldSelection != SelectedRoom)
	{
		OnSelectionChanged.ExecuteIfBound(SelectedRoom);
	}
}

void SDeckMapView::SelectRoom(FName RoomId, bool bFocusDeck)
{
	const FName Old = SelectedRoom;
	const UDeckMapDefinition* M = Map.Get();
	int32 Deck = INDEX_NONE;
	const FDeckMapRoom* Room = M ? M->FindRoom(RoomId, &Deck) : nullptr;
	SelectedRoom = Room ? RoomId : NAME_None;
	if (Room && bFocusDeck && FocusedDeck != INDEX_NONE && FocusedDeck != Deck)
	{
		FocusDeck(Deck, true);
	}
	if (Room && bFocusDeck)
	{
		const FVector2D A = M->GetRoomAnchor(*Room);
		Target.Focus = FVector(A.X, A.Y, DeckVisualZ(Deck));
	}
	Notify(Old);
}

void SDeckMapView::CycleSelection(int32 Direction)
{
	const TArray<FDeckMapMarker> Markers = GetVisibleMarkers();
	const UDeckMapDefinition* M = Map.Get();
	if (!M)
	{
		return;
	}
	if (Markers.Num() == 0)
	{
		// No marker: walk through the rooms of the focused deck instead.
		const int32 Deck = FocusedDeck == INDEX_NONE ? 0 : FocusedDeck;
		if (!M->Decks.IsValidIndex(Deck) || M->Decks[Deck].Rooms.Num() == 0)
		{
			return;
		}
		const TArray<FDeckMapRoom>& Rooms = M->Decks[Deck].Rooms;
		int32 Index = Rooms.IndexOfByPredicate([this](const FDeckMapRoom& R) { return R.Id == SelectedRoom; });
		for (int32 Tries = 0; Tries < Rooms.Num(); ++Tries)
		{
			Index = (Index + (Direction >= 0 ? 1 : -1) + Rooms.Num()) % Rooms.Num();
			if (IsRoomShown(Rooms[Index]) && !M->OutlineOnlyTypes.Contains(Rooms[Index].Type))
			{
				break;
			}
		}
		SelectRoom(Rooms[Index].Id, true);
		return;
	}

	int32 Index = Markers.IndexOfByPredicate([this](const FDeckMapMarker& Mk) { return DeckMapViewPrivate::MarkerKey(Mk) == SelectedMarkerKey; });
	Index = Index == INDEX_NONE ? (Direction >= 0 ? 0 : Markers.Num() - 1) : (Index + (Direction >= 0 ? 1 : -1) + Markers.Num()) % Markers.Num();
	SelectedMarkerKey = DeckMapViewPrivate::MarkerKey(Markers[Index]);

	FName Room;
	int32 Deck = INDEX_NONE;
	FVector2D Plan;
	if (M->ResolveAnchor(Markers[Index].Anchor, Room, Deck, Plan))
	{
		SelectRoom(Room, true);
		Target.Focus = FVector(Plan.X, Plan.Y, DeckVisualZ(Deck));
	}
}

void SDeckMapView::ConfirmSelection()
{
	if (!SelectedMarkerKey.IsEmpty())
	{
		for (const FDeckMapMarker& Marker : GetVisibleMarkers())
		{
			if (DeckMapViewPrivate::MarkerKey(Marker) == SelectedMarkerKey)
			{
				OnMarkerClicked.ExecuteIfBound(Marker);
				return;
			}
		}
	}
	if (!SelectedRoom.IsNone())
	{
		OnRoomClicked.ExecuteIfBound(SelectedRoom, true);
	}
}

// =============================================================================================
// Mouse

FReply SDeckMapView::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const FVector2D Local = FVector2D(MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition()));
	PressPosition = Local;
	LastMouse = Local;
	bDragged = false;
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bLeftDown = true;
	}
	else if (MouseEvent.GetEffectingButton() == EKeys::RightMouseButton || MouseEvent.GetEffectingButton() == EKeys::MiddleMouseButton)
	{
		bRightDown = true;
	}
	else
	{
		return FReply::Unhandled();
	}
	return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SDeckMapView::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const FVector2D Local = FVector2D(MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition()));
	const bool bWasLeft = bLeftDown && MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton;
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bLeftDown = false;
	}
	else
	{
		bRightDown = false;
	}

	if (bWasLeft && !bDragged)
	{
		// Deck rail first, then pins, then rooms (top-most drawn last).
		for (const FPickDeck& Deck : PickDecks)
		{
			if (Deck.Rect.ContainsPoint(FVector2f(Local)))
			{
				FocusDeck(Deck.Deck, true);
				return FReply::Handled().ReleaseMouseCapture();
			}
		}

		const FPickMarker* BestMarker = nullptr;
		double BestDist = TNumericLimits<double>::Max();
		for (const FPickMarker& Pin : PickMarkers)
		{
			const double D = FVector2D::Distance(Pin.Screen, Local);
			if (D <= Pin.Radius * 1.4 && D < BestDist)
			{
				BestDist = D;
				BestMarker = &Pin;
			}
		}
		if (BestMarker)
		{
			const FDeckMapMarker Marker = BestMarker->Marker;
			SelectedMarkerKey = DeckMapViewPrivate::MarkerKey(Marker);
			SelectRoom(BestMarker->RoomId, false);
			OnMarkerClicked.ExecuteIfBound(Marker);
			return FReply::Handled().ReleaseMouseCapture();
		}

		for (int32 i = PickRooms.Num() - 1; i >= 0; --i)
		{
			const FPickRoom& Pick = PickRooms[i];
			if (DeckMapGeometry::PolygonContains(Pick.Loop, Local) && (Pick.Hole.Num() == 0 || !DeckMapGeometry::PolygonContains(Pick.Hole, Local)))
			{
				const bool bWasSelected = SelectedRoom == Pick.RoomId;
				const FName RoomId = Pick.RoomId;
				SelectedMarkerKey.Reset();
				SelectRoom(RoomId, false);
				OnRoomClicked.ExecuteIfBound(RoomId, bWasSelected);
				return FReply::Handled().ReleaseMouseCapture();
			}
		}

		// Empty space: clear the selection.
		const FName Old = SelectedRoom;
		SelectedRoom = NAME_None;
		SelectedMarkerKey.Reset();
		Notify(Old);
	}

	if (!bLeftDown && !bRightDown)
	{
		return FReply::Handled().ReleaseMouseCapture();
	}
	return FReply::Handled();
}

FReply SDeckMapView::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const FVector2D Local = FVector2D(MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition()));
	const FVector2D Delta = Local - LastMouse;
	LastMouse = Local;

	if (bLeftDown)
	{
		if (FVector2D::Distance(Local, PressPosition) > 4.0)
		{
			bDragged = true;
		}
		if (bDragged)
		{
			Orbit(static_cast<float>(Delta.X * 0.35), static_cast<float>(Delta.Y * 0.25));
		}
		return FReply::Handled();
	}
	if (bRightDown)
	{
		bDragged = true;
		Pan(Delta);
		return FReply::Handled();
	}

	// Hover.
	HoveredRoom = NAME_None;
	HoveredMarkerKey.Reset();
	for (const FPickMarker& Pin : PickMarkers)
	{
		if (FVector2D::Distance(Pin.Screen, Local) <= Pin.Radius * 1.4)
		{
			HoveredMarkerKey = DeckMapViewPrivate::MarkerKey(Pin.Marker);
			HoveredRoom = Pin.RoomId;
			return FReply::Unhandled();
		}
	}
	for (int32 i = PickRooms.Num() - 1; i >= 0; --i)
	{
		const FPickRoom& Pick = PickRooms[i];
		if (DeckMapGeometry::PolygonContains(Pick.Loop, Local) && (Pick.Hole.Num() == 0 || !DeckMapGeometry::PolygonContains(Pick.Hole, Local)))
		{
			HoveredRoom = Pick.RoomId;
			break;
		}
	}
	return FReply::Unhandled();
}

FReply SDeckMapView::OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	Zoom(FMath::Pow(1.15f, MouseEvent.GetWheelDelta()));
	return FReply::Handled();
}

void SDeckMapView::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SLeafWidget::OnMouseLeave(MouseEvent);
	HoveredRoom = NAME_None;
	HoveredMarkerKey.Reset();
}
