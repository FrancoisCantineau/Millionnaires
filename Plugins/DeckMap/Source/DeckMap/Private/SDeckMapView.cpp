#include "SDeckMapView.h"

#include "DeckMapDefinition.h"
#include "DeckMapSubsystem.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

namespace
{
	FLinearColor WithAlpha(FLinearColor C, float A)
	{
		C.A = A;
		return C;
	}

	FLinearColor Scale(const FLinearColor& C, float S)
	{
		return FLinearColor(C.R * S, C.G * S, C.B * S, C.A);
	}

	FString MarkerKey(const FDeckMapMarker& M)
	{
		return M.Source.ToString() + TEXT("/") + M.Id.ToString();
	}

	const float RailWidth = 150.f;
}

// =============================================================================================
// Painter

void SDeckMapView::FPainter::Tri(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Color)
{
	if (Color.A <= 0.003f)
	{
		return;
	}
	const FColor Col = Color.ToFColor(true);
	const SlateIndex Base = static_cast<SlateIndex>(Verts.Num());
	Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Transform, FVector2f(A), FVector2f(0.f, 0.f), Col));
	Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Transform, FVector2f(B), FVector2f(0.f, 0.f), Col));
	Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Transform, FVector2f(C), FVector2f(0.f, 0.f), Col));
	Indices.Add(Base);
	Indices.Add(Base + 1);
	Indices.Add(Base + 2);
}

void SDeckMapView::FPainter::Quad(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D, const FLinearColor& Color)
{
	Tri(A, B, C, Color);
	Tri(A, C, D, Color);
}

void SDeckMapView::FPainter::Line(const FVector2D& A, const FVector2D& B, float Thickness, const FLinearColor& Color)
{
	const FVector2D Dir = B - A;
	const double Len = Dir.Size();
	if (Len < 0.01)
	{
		return;
	}
	const FVector2D N = FVector2D(-Dir.Y, Dir.X) / Len * (Thickness * 0.5);
	Quad(A + N, B + N, B - N, A - N, Color);
}

void SDeckMapView::FPainter::Polyline(const TArray<FVector2D>& Points, bool bClosed, float Thickness, const FLinearColor& Color)
{
	const int32 N = Points.Num();
	for (int32 i = 0; i + 1 < N; ++i)
	{
		Line(Points[i], Points[i + 1], Thickness, Color);
	}
	if (bClosed && N > 2)
	{
		Line(Points[N - 1], Points[0], Thickness, Color);
	}
}

void SDeckMapView::FPainter::ConvexFan(const TArray<FVector2D>& Points, const FLinearColor& Color)
{
	for (int32 i = 1; i + 1 < Points.Num(); ++i)
	{
		Tri(Points[0], Points[i], Points[i + 1], Color);
	}
}

void SDeckMapView::FPainter::Disc(const FVector2D& Center, float Radius, const FLinearColor& Color, int32 Segments)
{
	FVector2D Prev = Center + FVector2D(Radius, 0.0);
	for (int32 i = 1; i <= Segments; ++i)
	{
		const double Q = 2.0 * PI * i / Segments;
		const FVector2D Next = Center + FVector2D(FMath::Cos(Q), FMath::Sin(Q)) * Radius;
		Tri(Center, Prev, Next, Color);
		Prev = Next;
	}
}

void SDeckMapView::FPainter::Ringline(const FVector2D& Center, float Radius, float Thickness, const FLinearColor& Color, int32 Segments)
{
	TArray<FVector2D> Points;
	for (int32 i = 0; i < Segments; ++i)
	{
		const double Q = 2.0 * PI * i / Segments;
		Points.Add(Center + FVector2D(FMath::Cos(Q), FMath::Sin(Q)) * Radius);
	}
	Polyline(Points, true, Thickness, Color);
}

// =============================================================================================
// Setup

void SDeckMapView::Construct(const FArguments& InArgs)
{
	OnRoomClicked = InArgs._OnRoomClicked;
	OnMarkerClicked = InArgs._OnMarkerClicked;
	OnSelectionChanged = InArgs._OnSelectionChanged;
	OnFocusedDeckChanged = InArgs._OnFocusedDeckChanged;
	SetCanTick(true);
	// Pulses and the moving route need a repaint every frame.
	ForceVolatile(true);
}

void SDeckMapView::SetMap(UDeckMapDefinition* InMap)
{
	if (Map.Get() != InMap)
	{
		Map = InMap;
		const FName Old = SelectedRoom;
		SelectedRoom = NAME_None;
		HoveredRoom = NAME_None;
		SelectedMarkerKey.Reset();
		FocusedDeck = INDEX_NONE;
		bNeedsFraming = true;
		Notify(Old);
	}
}

void SDeckMapView::SetSubsystem(UDeckMapSubsystem* InSubsystem)
{
	Subsystem = InSubsystem;
}

void SDeckMapView::SetStyle(const FDeckMapStyle& InStyle)
{
	const bool bFirst = !Map.IsValid() || bNeedsFraming;
	Style = InStyle;
	if (bFirst)
	{
		GetDefaultAngles(Target.Yaw, Target.Pitch);
		Current.Yaw = Target.Yaw;
		Current.Pitch = Target.Pitch;
	}
}

void SDeckMapView::GetDefaultAngles(double& OutYaw, double& OutPitch) const
{
	const UDeckMapDefinition* M = Map.Get();
	const bool bMapCamera = M && M->bOverrideCamera;
	OutYaw = bMapCamera ? M->CameraYaw : Style.DefaultYaw;
	OutPitch = FMath::Clamp<double>(bMapCamera ? M->CameraPitch : Style.DefaultPitch, Style.MinPitch, Style.MaxPitch);
}

void SDeckMapView::SetOptions(bool bInShowPlayer, bool bInShowRoute, const TArray<FName>& InHiddenSources)
{
	bShowPlayer = bInShowPlayer;
	bShowRoute = bInShowRoute;
	HiddenSources = InHiddenSources;
}

FVector2D SDeckMapView::ComputeDesiredSize(float) const
{
	return FVector2D(800.0, 450.0);
}

// =============================================================================================
// Projection

double SDeckMapView::DeckVisualZ(int32 DeckIndex) const
{
	const UDeckMapDefinition* M = Map.Get();
	if (!M || !M->Decks.IsValidIndex(DeckIndex))
	{
		return 0.0;
	}
	return (M->Decks[DeckIndex].FloorZ - M->Decks[0].FloorZ) * Style.VerticalScale + DeckIndex * Style.ExplodeGap;
}

FVector2D SDeckMapView::RotateDir(const FVector2D& D) const
{
	const double A = FMath::DegreesToRadians(Current.Yaw);
	const double C = FMath::Cos(A);
	const double S = FMath::Sin(A);
	return FVector2D(D.X * C - D.Y * S, D.X * S + D.Y * C);
}

FVector2D SDeckMapView::Project(const FVector& P, const FVector2D& Center) const
{
	const FVector Rel = P - Current.Focus;
	const FVector2D R = RotateDir(FVector2D(Rel.X, Rel.Y));
	const double Pitch = FMath::DegreesToRadians(Current.Pitch);
	return FVector2D(Center.X + Current.Zoom * R.X, Center.Y + Current.Zoom * (R.Y * FMath::Sin(Pitch) - Rel.Z * FMath::Cos(Pitch)));
}

double SDeckMapView::Depth(const FVector& P) const
{
	const FVector Rel = P - Current.Focus;
	const FVector2D R = RotateDir(FVector2D(Rel.X, Rel.Y));
	const double Pitch = FMath::DegreesToRadians(Current.Pitch);
	return R.Y * FMath::Cos(Pitch) + Rel.Z * FMath::Sin(Pitch);
}

int32 SDeckMapView::VisibleTopDeck() const
{
	const UDeckMapDefinition* M = Map.Get();
	if (!M)
	{
		return INDEX_NONE;
	}
	return FocusedDeck == INDEX_NONE ? M->Decks.Num() - 1 : FocusedDeck;
}

float SDeckMapView::DeckOpacity(int32 DeckIndex) const
{
	if (FocusedDeck == INDEX_NONE || DeckIndex == FocusedDeck)
	{
		return Style.RoomOpacity;
	}
	return DeckIndex < FocusedDeck ? Style.LowerDeckOpacity : Style.UpperDeckOpacity;
}

bool SDeckMapView::IsRoomShown(const FDeckMapRoom& Room) const
{
	if (!Room.bHiddenUntilRevealed)
	{
		return true;
	}
	const UDeckMapSubsystem* Sub = Subsystem.Get();
	return Sub && Sub->IsRoomRevealed(Room.Id);
}

float SDeckMapView::RoomHeight(const FDeckMapRoom& Room) const
{
	const UDeckMapDefinition* M = Map.Get();
	if (Room.HeightOverride > 0.f)
	{
		return Room.HeightOverride;
	}
	if (M && M->GroundTypes.Contains(Room.Type))
	{
		return 0.35f;
	}
	return M ? M->RoomHeight : 1.6f;
}

FLinearColor SDeckMapView::MarkerColor(const FDeckMapMarker& Marker) const
{
	if (Marker.Color.A > 0.f)
	{
		return Marker.Color;
	}
	const FLinearColor* Found = Style.MarkerColors.Find(Marker.Kind);
	return Found ? *Found : Style.DefaultMarkerColor;
}

void SDeckMapView::ComputeBounds(FBox& OutBox) const
{
	OutBox.Init();
	const UDeckMapDefinition* M = Map.Get();
	if (!M)
	{
		return;
	}
	FDeckMapOutline Outline;
	for (int32 d = 0; d < M->Decks.Num(); ++d)
	{
		if (FocusedDeck != INDEX_NONE && d != FocusedDeck)
		{
			continue;
		}
		const double Z = DeckVisualZ(d);
		for (const FDeckMapRoom& Room : M->Decks[d].Rooms)
		{
			if (!IsRoomShown(Room))
			{
				continue;
			}
			DeckMapGeometry::BuildOutline(Room, Outline, 16);
			for (const FVector2D& P : Outline.Outer)
			{
				OutBox += FVector(P.X, P.Y, Z);
				OutBox += FVector(P.X, P.Y, Z + RoomHeight(Room));
			}
		}
	}
}

// =============================================================================================
// Camera

void SDeckMapView::ResetCamera(bool bSnap)
{
	if (!bHasSize)
	{
		// Framed on the first tick, when the widget knows its size.
		bNeedsFraming = true;
		return;
	}
	FBox Box;
	ComputeBounds(Box);
	if (!Box.IsValid)
	{
		return;
	}

	GetDefaultAngles(Target.Yaw, Target.Pitch);
	Target.Focus = Box.GetCenter();

	// Fit the projected corners of the bounds at the target angles (zoom 1, centred on the box).
	const double YawRad = FMath::DegreesToRadians(Target.Yaw);
	const double Pitch = FMath::DegreesToRadians(Target.Pitch);
	const double Cy = FMath::Cos(YawRad);
	const double Sy = FMath::Sin(YawRad);
	FBox2D Screen(ForceInit);
	for (int32 Corner = 0; Corner < 8; ++Corner)
	{
		const FVector P(
			(Corner & 1) ? Box.Max.X : Box.Min.X,
			(Corner & 2) ? Box.Max.Y : Box.Min.Y,
			(Corner & 4) ? Box.Max.Z : Box.Min.Z);
		const FVector Rel = P - Target.Focus;
		const double RX = Rel.X * Cy - Rel.Y * Sy;
		const double RY = Rel.X * Sy + Rel.Y * Cy;
		Screen += FVector2D(RX, RY * FMath::Sin(Pitch) - Rel.Z * FMath::Cos(Pitch));
	}
	const double AvailW = FMath::Max(LastSize.X - (Style.bShowDeckRail ? RailWidth * Style.UIScale : 0.f), 100.0);
	const double AvailH = FMath::Max(LastSize.Y - 40.0 * Style.UIScale, 100.0);
	const FVector2D Need = Screen.GetSize();
	Target.Zoom = FMath::Min(AvailW * 0.9 / FMath::Max(Need.X, 1.0), AvailH * 0.9 / FMath::Max(Need.Y, 1.0));
	// Centre the projected box (it is not symmetric around the focus once tilted).
	const FVector2D Off = Screen.GetCenter();
	const FVector2D OffPlan(Off.X, Off.Y / FMath::Max(FMath::Sin(Pitch), 0.1));
	// Inverse yaw rotation of the screen offset gives the plan offset.
	Target.Focus.X += OffPlan.X * Cy + OffPlan.Y * Sy;
	Target.Focus.Y += -OffPlan.X * Sy + OffPlan.Y * Cy;

	if (bSnap)
	{
		Current = Target;
	}
	bNeedsFraming = false;
}

void SDeckMapView::FocusOn(const FVector& MapPoint)
{
	Target.Focus = MapPoint;
}

void SDeckMapView::Orbit(float DeltaYaw, float DeltaPitch)
{
	Target.Yaw += DeltaYaw;
	Target.Pitch = FMath::Clamp<double>(Target.Pitch + DeltaPitch, Style.MinPitch, Style.MaxPitch);
}

void SDeckMapView::Zoom(float Factor)
{
	if (Factor > 0.f)
	{
		Target.Zoom = FMath::Clamp(Target.Zoom * Factor, 0.05, 400.0);
	}
}

void SDeckMapView::Pan(const FVector2D& ScreenDelta)
{
	const double Pitch = FMath::DegreesToRadians(Current.Pitch);
	const double Xr = -ScreenDelta.X / Current.Zoom;
	const double Yr = -ScreenDelta.Y / (Current.Zoom * FMath::Max(FMath::Sin(Pitch), 0.2));
	const double A = FMath::DegreesToRadians(Current.Yaw);
	const double C = FMath::Cos(A);
	const double S = FMath::Sin(A);
	// Inverse of the yaw rotation.
	Target.Focus.X += Xr * C + Yr * S;
	Target.Focus.Y += -Xr * S + Yr * C;
}

void SDeckMapView::FocusDeck(int32 DeckIndex, bool bReframe)
{
	const UDeckMapDefinition* M = Map.Get();
	if (!M)
	{
		return;
	}
	const int32 NewDeck = M->Decks.IsValidIndex(DeckIndex) ? DeckIndex : INDEX_NONE;
	if (NewDeck == FocusedDeck && !bReframe)
	{
		return;
	}
	const bool bChanged = NewDeck != FocusedDeck;
	FocusedDeck = NewDeck;
	if (bReframe)
	{
		// Keep the angle the player chose, re-frame the decks shown.
		const double Yaw = Target.Yaw;
		const double Pitch = Target.Pitch;
		ResetCamera(false);
		Target.Yaw = Yaw;
		Target.Pitch = Pitch;
	}
	if (bChanged)
	{
		OnFocusedDeckChanged.ExecuteIfBound(FocusedDeck);
	}
}

void SDeckMapView::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SLeafWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	CurrentTime = InCurrentTime;
	LastSize = FVector2D(AllottedGeometry.GetLocalSize());
	bHasSize = LastSize.X > 10.0 && LastSize.Y > 10.0;

	if (bNeedsFraming && Map.IsValid() && bHasSize)
	{
		ResetCamera(true);
	}

	const double Alpha = 1.0 - FMath::Exp(-static_cast<double>(Style.CameraSmoothing) * InDeltaTime);
	Current.Yaw = FMath::Lerp(Current.Yaw, Target.Yaw, Alpha);
	Current.Pitch = FMath::Lerp(Current.Pitch, Target.Pitch, Alpha);
	// Zoom in log space feels even.
	Current.Zoom = FMath::Exp(FMath::Lerp(FMath::Loge(FMath::Max(Current.Zoom, 0.0001)), FMath::Loge(FMath::Max(Target.Zoom, 0.0001)), Alpha));
	Current.Focus = FMath::Lerp(Current.Focus, Target.Focus, Alpha);
}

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

	int32 Index = Markers.IndexOfByPredicate([this](const FDeckMapMarker& Mk) { return MarkerKey(Mk) == SelectedMarkerKey; });
	Index = Index == INDEX_NONE ? (Direction >= 0 ? 0 : Markers.Num() - 1) : (Index + (Direction >= 0 ? 1 : -1) + Markers.Num()) % Markers.Num();
	SelectedMarkerKey = MarkerKey(Markers[Index]);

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
			if (MarkerKey(Marker) == SelectedMarkerKey)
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
			SelectedMarkerKey = MarkerKey(Marker);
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
			HoveredMarkerKey = MarkerKey(Pin.Marker);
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

// =============================================================================================
// Paint

void SDeckMapView::PaintRoom(FPainter& P, const FDeckMapRoom& Room, int32 DeckIndex, const FVector2D& Center, float Opacity,
	bool bGhost, double Time, TArray<FTextItem>& Texts) const
{
	const UDeckMapDefinition* M = Map.Get();
	const UDeckMapSubsystem* Sub = Subsystem.Get();

	FDeckMapOutline Outline;
	DeckMapGeometry::BuildOutline(Room, Outline);
	if (!Outline.IsValid())
	{
		return;
	}

	const double Z0 = DeckVisualZ(DeckIndex);
	const int32 TopDeck = FMath::Min(DeckIndex + Room.Span - 1, FMath::Max(VisibleTopDeck(), DeckIndex));
	const double ZTop = (Room.Span > 1 ? DeckVisualZ(TopDeck) : Z0) + RoomHeight(Room);
	const FVector2D RoomCenter = Room.GetCenter();

	const bool bSelected = Room.Id == SelectedRoom;
	const bool bHovered = Room.Id == HoveredRoom;
	const bool bOutlineOnly = M->OutlineOnlyTypes.Contains(Room.Type);
	const FDeckMapZoneState State = Sub ? Sub->GetRoomState(*M, Room.Id) : FDeckMapZoneState();

	FLinearColor Base = M->GetTypeColor(Room.Type);
	if (State.bPowerOff)
	{
		Base = FLinearColor::LerpUsingHSV(Base, Style.PowerOff, 0.75f);
	}
	if (State.Danger01 > 0.f)
	{
		Base = FLinearColor::LerpUsingHSV(Base, Style.Danger, FMath::Clamp(State.Danger01, 0.f, 1.f) * 0.6f);
	}
	if (bSelected || bHovered)
	{
		Base = FMath::Lerp(Base, Style.Accent, bSelected ? 0.3f : 0.15f);
	}
	Base.A = 1.f;

	auto ToScreen = [&](const TArray<FVector2D>& Loop, double Z)
	{
		TArray<FVector2D> Out;
		Out.Reserve(Loop.Num());
		for (const FVector2D& Pt : Loop)
		{
			Out.Add(Project(FVector(Pt.X, Pt.Y, Z), Center));
		}
		return Out;
	};

	const TArray<FVector2D> OuterTop = ToScreen(Outline.Outer, ZTop);
	const TArray<FVector2D> InnerTop = Outline.bBand ? ToScreen(Outline.Inner, ZTop) : TArray<FVector2D>();
	const float Ui = Style.UIScale;
	const FLinearColor Edge = WithAlpha(FMath::Lerp(Base, FLinearColor::White, 0.35f), FMath::Min(1.f, Opacity * 1.1f));

	if (bGhost || bOutlineOnly)
	{
		// Decks above the focused one / voids: outline only.
		const FLinearColor Ghost = WithAlpha(Edge, bGhost ? Opacity : Opacity * 0.6f);
		P.Polyline(OuterTop, Outline.bClosed || !Outline.bBand, 1.f * Ui, Ghost);
		if (Outline.bBand)
		{
			P.Polyline(InnerTop, Outline.bClosed, 1.f * Ui, Ghost);
		}
		return;
	}

	// ---- Walls facing the camera.
	auto Wall = [&](const FVector2D& A, const FVector2D& B, const FVector2D& Ref, bool bTowardRef)
	{
		FVector2D N(B.Y - A.Y, A.X - B.X);
		const FVector2D Mid = (A + B) * 0.5;
		const double Side = FVector2D::DotProduct(N, Mid - Ref);
		if ((Side < 0.0) != bTowardRef)
		{
			N = -N;
		}
		const FVector2D Nr = RotateDir(N.GetSafeNormal());
		if (Nr.Y <= 0.02)
		{
			return;
		}
		const float Shade = 0.32f + 0.22f * static_cast<float>(FMath::Clamp(Nr.X * 0.5 + Nr.Y * 0.7, -1.0, 1.0));
		const FLinearColor C = WithAlpha(Scale(Base, Shade), Opacity);
		P.Quad(Project(FVector(A.X, A.Y, Z0), Center), Project(FVector(B.X, B.Y, Z0), Center),
			Project(FVector(B.X, B.Y, ZTop), Center), Project(FVector(A.X, A.Y, ZTop), Center), C);
	};

	const int32 NO = Outline.Outer.Num();
	const int32 OuterEdges = (Outline.bBand && !Outline.bClosed) ? NO - 1 : NO;
	for (int32 i = 0; i < OuterEdges; ++i)
	{
		Wall(Outline.Outer[i], Outline.Outer[(i + 1) % NO], RoomCenter, false);
	}
	if (Outline.bBand)
	{
		const int32 NI = Outline.Inner.Num();
		const int32 InnerEdges = Outline.bClosed ? NI : NI - 1;
		for (int32 i = 0; i < InnerEdges; ++i)
		{
			Wall(Outline.Inner[i], Outline.Inner[(i + 1) % NI], RoomCenter, true);
		}
		if (!Outline.bClosed && NI > 1)
		{
			const FVector2D BandMid = (Outline.Outer[NO / 2] + Outline.Inner[NI / 2]) * 0.5;
			Wall(Outline.Outer[0], Outline.Inner[0], BandMid, false);
			Wall(Outline.Outer[NO - 1], Outline.Inner[NI - 1], BandMid, false);
		}
	}

	// ---- Top.
	const FLinearColor TopColor = WithAlpha(Scale(Base, 0.52f), Opacity);
	if (Outline.bBand)
	{
		const int32 N = OuterTop.Num();
		const int32 Strips = Outline.bClosed ? N : N - 1;
		for (int32 i = 0; i < Strips; ++i)
		{
			const int32 j = (i + 1) % N;
			P.Quad(OuterTop[i], OuterTop[j], InnerTop[j], InnerTop[i], TopColor);
		}
	}
	else
	{
		P.ConvexFan(OuterTop, TopColor);
	}

	// ---- Edges and states.
	float EdgeWidth = 1.2f * Ui;
	FLinearColor EdgeColor = Edge;
	if (State.bAlert)
	{
		const float Pulse = 0.5f + 0.5f * FMath::Sin(static_cast<float>(Time) * 6.f);
		EdgeColor = WithAlpha(Style.Alert, FMath::Lerp(0.45f, 1.f, Pulse) * FMath::Max(Opacity, 0.5f));
		EdgeWidth = 2.6f * Ui;
	}
	if (bSelected)
	{
		EdgeColor = WithAlpha(Style.Accent, 1.f);
		EdgeWidth = 2.8f * Ui;
	}
	else if (bHovered)
	{
		EdgeColor = WithAlpha(Style.Accent, 0.8f);
		EdgeWidth = 2.f * Ui;
	}

	if (Outline.bBand && !Outline.bClosed)
	{
		TArray<FVector2D> Loop = OuterTop;
		for (int32 i = InnerTop.Num() - 1; i >= 0; --i)
		{
			Loop.Add(InnerTop[i]);
		}
		P.Polyline(Loop, true, EdgeWidth, EdgeColor);
	}
	else
	{
		P.Polyline(OuterTop, true, EdgeWidth, EdgeColor);
		if (Outline.bBand)
		{
			P.Polyline(InnerTop, true, EdgeWidth, EdgeColor);
		}
	}

	if (State.bBlocked && OuterTop.Num() >= 4)
	{
		const int32 N = OuterTop.Num();
		const FLinearColor Cross = WithAlpha(Style.Alert, 0.7f * Opacity);
		P.Line(OuterTop[0], OuterTop[N / 2], 1.5f * Ui, Cross);
		P.Line(OuterTop[N / 4], OuterTop[(3 * N) / 4], 1.5f * Ui, Cross);
	}

	// ---- Picking (only rooms of the decks you are looking at).
	if (FocusedDeck == INDEX_NONE || DeckIndex == FocusedDeck || (DeckIndex < FocusedDeck && DeckIndex + Room.Span - 1 >= FocusedDeck))
	{
		FPickRoom& Pick = PickRooms.AddDefaulted_GetRef();
		Pick.RoomId = Room.Id;
		Pick.Deck = DeckIndex;
		if (Outline.bBand && !Outline.bClosed)
		{
			Pick.Loop = OuterTop;
			for (int32 i = InnerTop.Num() - 1; i >= 0; --i)
			{
				Pick.Loop.Add(InnerTop[i]);
			}
		}
		else
		{
			Pick.Loop = OuterTop;
			Pick.Hole = InnerTop;
		}

		// ---- Name.
		FBox2D ScreenBox(ForceInit);
		for (const FVector2D& Pt : OuterTop)
		{
			ScreenBox += Pt;
		}
		const double ScreenSize = ScreenBox.GetSize().Size();
		const bool bFocusedDeck = FocusedDeck == DeckIndex || (FocusedDeck == INDEX_NONE && M->Decks.Num() == 1);
		const float MinSize = Style.LabelMinScreenSize * (bFocusedDeck ? 1.f : 2.5f);
		if (bSelected || bHovered || (Style.bLabelAllRooms && ScreenSize >= MinSize && !M->GroundTypes.Contains(Room.Type)))
		{
			const FVector2D A = M->GetRoomAnchor(Room);
			FTextItem& Item = Texts.AddDefaulted_GetRef();
			Item.Text = Room.Name.ToString();
			Item.Position = Project(FVector(A.X, A.Y, ZTop), Center);
			Item.Color = bSelected ? Style.Accent : (State.bPowerOff ? Style.TextDim : Style.Text);
			Item.bPlate = bSelected || bHovered;
			Item.bBold = bSelected;
			Item.SizeScale = bSelected ? 1.1f : 0.95f;
			Item.Priority = bSelected ? 100 : (bHovered ? 90 : (bFocusedDeck ? 10 : 0));
			Item.bCanHide = !bSelected && !bHovered;
		}
		else if (M->GroundTypes.Contains(Room.Type) && ScreenSize >= MinSize)
		{
			// Section names sit at the top edge of the section.
			const FVector2D A(RoomCenter.X, Room.Position.Y + FMath::Min(10.0, Room.Size.Y * 0.08));
			FTextItem& Item = Texts.AddDefaulted_GetRef();
			Item.Text = Room.Name.ToString().ToUpper();
			Item.Position = Project(FVector(A.X, A.Y, ZTop), Center);
			Item.Color = Style.TextDim;
			Item.bPlate = false;
			Item.SizeScale = 0.9f;
			Item.Priority = -10;
			Item.bCanHide = true;
		}
	}
}

int32 SDeckMapView::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	PickRooms.Reset();
	PickMarkers.Reset();
	PickDecks.Reset();

	const FVector2D Size = FVector2D(AllottedGeometry.GetLocalSize());
	const float Ui = Style.UIScale;
	const double Time = CurrentTime;

	// Background.
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), &WhiteBrush, ESlateDrawEffect::None, Style.Background);

	const UDeckMapDefinition* M = Map.Get();
	if (!M || M->Decks.Num() == 0)
	{
		return LayerId + 1;
	}
	const UDeckMapSubsystem* Sub = Subsystem.Get();

	const float Rail = Style.bShowDeckRail && M->Decks.Num() > 1 ? RailWidth * Ui : 0.f;
	const FVector2D Center(Rail + (Size.X - Rail) * 0.5, Size.Y * 0.5 + 10.0 * Ui);

	FPainter Geo;
	Geo.Transform = AllottedGeometry.GetAccumulatedRenderTransform();
	FPainter Pins;
	Pins.Transform = Geo.Transform;
	TArray<FTextItem> Texts;

	const int32 TopDeck = VisibleTopDeck();

	// ---- Decks bottom to top.
	for (int32 d = 0; d < M->Decks.Num(); ++d)
	{
		const bool bAbove = FocusedDeck != INDEX_NONE && d > FocusedDeck;
		const float Opacity = DeckOpacity(d);
		if (Opacity <= 0.003f)
		{
			continue;
		}
		const FDeckMapDeck& Deck = M->Decks[d];
		const double Z = DeckVisualZ(d);

		// Floor plate: bounds of the deck, slightly larger.
		if (!bAbove && Style.Grid.A > 0.f)
		{
			FBox2D Bounds(ForceInit);
			FDeckMapOutline Outline;
			for (const FDeckMapRoom& Room : Deck.Rooms)
			{
				if (!IsRoomShown(Room))
				{
					continue;
				}
				DeckMapGeometry::BuildOutline(Room, Outline, 12);
				for (const FVector2D& Pt : Outline.Outer)
				{
					Bounds += Pt;
				}
			}
			if (Bounds.bIsValid)
			{
				const double Pad = FMath::Max(2.0, Bounds.GetSize().Size() * 0.03);
				const FVector2D Mn = Bounds.Min - FVector2D(Pad, Pad);
				const FVector2D Mx = Bounds.Max + FVector2D(Pad, Pad);
				const double Zp = Z - 0.05;
				const FVector2D C0 = Project(FVector(Mn.X, Mn.Y, Zp), Center);
				const FVector2D C1 = Project(FVector(Mx.X, Mn.Y, Zp), Center);
				const FVector2D C2 = Project(FVector(Mx.X, Mx.Y, Zp), Center);
				const FVector2D C3 = Project(FVector(Mn.X, Mx.Y, Zp), Center);
				const float PlateAlpha = Style.Grid.A * (d == FocusedDeck || FocusedDeck == INDEX_NONE ? 1.f : 0.5f);
				Geo.Quad(C0, C1, C2, C3, WithAlpha(Style.Grid, PlateAlpha));
				Geo.Polyline({ C0, C1, C2, C3 }, true, 1.f * Ui, WithAlpha(Style.Grid, FMath::Min(1.f, PlateAlpha * 4.f)));

				// Grid lines every 10 m (or 50 m on big maps).
				const double Step = Bounds.GetSize().GetMax() > 300.0 ? 50.0 : 10.0;
				const FLinearColor GridLine = WithAlpha(Style.Grid, PlateAlpha * 1.5f);
				for (double X = FMath::CeilToDouble(Mn.X / Step) * Step; X < Mx.X; X += Step)
				{
					Geo.Line(Project(FVector(X, Mn.Y, Zp), Center), Project(FVector(X, Mx.Y, Zp), Center), 0.8f * Ui, GridLine);
				}
				for (double Y = FMath::CeilToDouble(Mn.Y / Step) * Step; Y < Mx.Y; Y += Step)
				{
					Geo.Line(Project(FVector(Mn.X, Y, Zp), Center), Project(FVector(Mx.X, Y, Zp), Center), 0.8f * Ui, GridLine);
				}
			}
		}

		// Rooms: ground slabs first, then far to near.
		TArray<const FDeckMapRoom*> Order;
		for (const FDeckMapRoom& Room : Deck.Rooms)
		{
			if (IsRoomShown(Room))
			{
				Order.Add(&Room);
			}
		}
		Order.StableSort([this, M, Z](const FDeckMapRoom& A, const FDeckMapRoom& B)
		{
			const bool GA = M->GroundTypes.Contains(A.Type);
			const bool GB = M->GroundTypes.Contains(B.Type);
			if (GA != GB)
			{
				return GA;
			}
			const FVector2D CA = A.GetCenter();
			const FVector2D CB = B.GetCenter();
			return Depth(FVector(CA.X, CA.Y, Z)) < Depth(FVector(CB.X, CB.Y, Z));
		});

		for (const FDeckMapRoom* Room : Order)
		{
			PaintRoom(Geo, *Room, d, Center, Opacity, bAbove, Time, Texts);
		}
	}

	// ---- Links of the selected room.
	if (Style.bShowLinksOfSelection && !SelectedRoom.IsNone())
	{
		for (const FDeckMapLink& Link : M->Links)
		{
			if ((Link.From != SelectedRoom && Link.To != SelectedRoom) || (Sub && !Sub->IsLinkVisible(*M, Link)))
			{
				continue;
			}
			int32 DA = INDEX_NONE;
			int32 DB = INDEX_NONE;
			const FDeckMapRoom* RA = M->FindRoom(Link.From, &DA);
			const FDeckMapRoom* RB = M->FindRoom(Link.To, &DB);
			if (!RA || !RB || DA > TopDeck || DB > TopDeck)
			{
				continue;
			}
			const FVector2D PA = M->GetRoomAnchor(*RA);
			const FVector2D PB = M->GetRoomAnchor(*RB);
			const bool bUsable = !Sub || Sub->IsLinkUsable(*M, Link);
			const FLinearColor C = bUsable ? WithAlpha(Style.Accent, 0.75f) : WithAlpha(Style.Alert, 0.6f);
			const FVector2D SA = Project(FVector(PA.X, PA.Y, DeckVisualZ(DA) + RoomHeight(*RA) + 0.2), Center);
			const FVector2D SB = Project(FVector(PB.X, PB.Y, DeckVisualZ(DB) + RoomHeight(*RB) + 0.2), Center);
			Geo.Line(SA, SB, 1.6f * Ui, C);
			Geo.Disc(SB, 2.5f * Ui, C, 8);
			Geo.Disc(SA, 2.5f * Ui, C, 8);
		}
	}

	// ---- Route.
	if (bShowRoute && Sub)
	{
		const TArray<FName> Route = Sub->ComputeRouteIds(*M);
		if (Route.Num() > 1)
		{
			TArray<FVector2D> Points;
			for (int32 i = 0; i < Route.Num(); ++i)
			{
				int32 Deck = INDEX_NONE;
				const FDeckMapRoom* Room = M->FindRoom(Route[i], &Deck);
				if (!Room)
				{
					continue;
				}
				const FVector2D A = M->GetRoomAnchor(*Room);
				const double H = RoomHeight(*Room) + 0.4;
				auto DeckOf = [M](FName Id)
				{
					int32 Dk = INDEX_NONE;
					M->FindRoom(Id, &Dk);
					return Dk;
				};
				int32 Enter = Deck;
				int32 Exit = Deck;
				if (Room->Span > 1)
				{
					const int32 MaxDeck = Deck + Room->Span - 1;
					if (i > 0) { Enter = FMath::Clamp(DeckOf(Route[i - 1]), Deck, MaxDeck); }
					if (i + 1 < Route.Num()) { Exit = FMath::Clamp(DeckOf(Route[i + 1]), Deck, MaxDeck); }
					if (i == 0) { Enter = Exit; }
					if (i + 1 == Route.Num()) { Exit = Enter; }
				}
				Points.Add(Project(FVector(A.X, A.Y, DeckVisualZ(Enter) + H), Center));
				if (Exit != Enter)
				{
					Points.Add(Project(FVector(A.X, A.Y, DeckVisualZ(Exit) + H), Center));
				}
			}

			Pins.Polyline(Points, false, 9.f * Ui, WithAlpha(Style.Route, 0.16f));
			Pins.Polyline(Points, false, 3.2f * Ui, WithAlpha(Style.Route, 0.9f));
			for (const FVector2D& Pt : Points)
			{
				Pins.Disc(Pt, 2.4f * Ui, WithAlpha(Style.Route, 0.95f), 8);
			}

			// Moving dots along the way.
			const double Spacing = 22.0 * Ui;
			double Offset = FMath::Fmod(Time * 45.0 * Ui, Spacing);
			for (int32 i = 0; i + 1 < Points.Num(); ++i)
			{
				const FVector2D Seg = Points[i + 1] - Points[i];
				const double Len = Seg.Size();
				double T = Offset;
				while (T < Len)
				{
					Pins.Disc(Points[i] + Seg * (T / Len), 2.f * Ui, WithAlpha(FLinearColor::White, 0.85f), 6);
					T += Spacing;
				}
				Offset = T - Len;
			}

			// Target ring.
			const float Pulse = static_cast<float>(FMath::Fmod(Time, 1.4) / 1.4);
			Pins.Ringline(Points.Last(), (6.f + 14.f * Pulse) * Ui, 2.f * Ui, WithAlpha(Style.Route, 1.f - Pulse));
		}
	}

	// ---- Player.
	FVector2D PlayerPlan;
	int32 PlayerDeck = INDEX_NONE;
	float PlayerYaw = 0.f;
	if (bShowPlayer && GetPlayerOnMap(PlayerPlan, PlayerDeck, PlayerYaw) && PlayerDeck <= TopDeck)
	{
		const FVector P3(PlayerPlan.X, PlayerPlan.Y, DeckVisualZ(PlayerDeck) + 0.3);
		const FVector2D S = Project(P3, Center);
		const double YawRad = FMath::DegreesToRadians(static_cast<double>(PlayerYaw));
		const FVector2D Fwd = FVector2D(Project(P3 + FVector(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.0) * 3.0, Center) - S).GetSafeNormal();
		const FVector2D Side(-Fwd.Y, Fwd.X);
		const float R = 9.f * Ui;
		const float Pulse = static_cast<float>(FMath::Fmod(Time, 1.6) / 1.6);
		Pins.Ringline(S, R + 16.f * Ui * Pulse, 2.f * Ui, WithAlpha(Style.Player, 0.9f * (1.f - Pulse)));
		Pins.Disc(S, R * 0.9f, WithAlpha(Style.Background, 0.9f));
		Pins.Tri(S + Fwd * R * 1.3, S - Fwd * R * 0.7 + Side * R * 0.8, S - Fwd * R * 0.7 - Side * R * 0.8, WithAlpha(Style.Player, 1.f));
		Pins.Ringline(S, R, 1.6f * Ui, WithAlpha(Style.Player, 1.f));
	}

	// ---- Markers (pins).
	if (Sub)
	{
		TMap<FName, int32> PerRoom;
		for (const FDeckMapMarker& Marker : GetVisibleMarkers())
		{
			FName RoomId;
			int32 Deck = INDEX_NONE;
			FVector2D Plan;
			if (!M->ResolveAnchor(Marker.Anchor, RoomId, Deck, Plan) || Deck > TopDeck)
			{
				continue;
			}
			const FDeckMapRoom* Room = M->FindRoom(RoomId);
			const double H = Room ? RoomHeight(*Room) : 1.0;
			int32& Count = PerRoom.FindOrAdd(RoomId);
			const FVector2D Base = Project(FVector(Plan.X, Plan.Y, DeckVisualZ(Deck) + H), Center);
			const FVector2D Head = Base + FVector2D((Count * 24.0 - 0.0) * Ui, -26.0 * Ui);
			++Count;

			const FString Key = MarkerKey(Marker);
			const bool bSel = Key == SelectedMarkerKey;
			const bool bHov = Key == HoveredMarkerKey;
			const float Dim = (FocusedDeck != INDEX_NONE && Deck < FocusedDeck) ? 0.45f : 1.f;
			const FLinearColor C = WithAlpha(MarkerColor(Marker), Dim);
			const float R = (bSel ? 11.f : 9.f) * Ui;

			Pins.Line(Base, Head, 1.5f * Ui, WithAlpha(C, 0.8f * Dim));
			Pins.Disc(Base, 2.f * Ui, C, 6);
			if (Marker.bPulse)
			{
				const float Pulse = static_cast<float>(FMath::Fmod(Time + Count * 0.3, 1.2) / 1.2);
				Pins.Ringline(Head, R + 12.f * Ui * Pulse, 1.6f * Ui, WithAlpha(C, (1.f - Pulse) * Dim));
			}
			Pins.Disc(Head, R, C, 18);
			Pins.Disc(Head, R - 2.2f * Ui, WithAlpha(Scale(MarkerColor(Marker), 0.25f), Dim), 18);
			Pins.Ringline(Head, R + 1.f * Ui, (bSel || bHov) ? 2.2f * Ui : 1.f * Ui, WithAlpha(bSel ? Style.Accent : FLinearColor::White, (bSel || bHov) ? 1.f : 0.5f * Dim));

			FTextItem& Glyph = Texts.AddDefaulted_GetRef();
			Glyph.Text = Marker.Glyph.IsEmpty() ? FString(TEXT("\u2022")) : Marker.Glyph;
			Glyph.Position = Head;
			Glyph.Color = WithAlpha(MarkerColor(Marker), Dim);
			Glyph.bPlate = false;
			Glyph.bBold = true;
			Glyph.SizeScale = 0.9f;
			Glyph.Priority = 200;

			if (bSel || bHov || Marker.Priority >= 50)
			{
				FString Label = Marker.Label.ToString();
				if ((bSel || bHov) && !Marker.Detail.IsEmpty())
				{
					Label += TEXT("\n") + Marker.Detail.ToString();
				}
				if (!Label.IsEmpty())
				{
					FTextItem& Item = Texts.AddDefaulted_GetRef();
					Item.Text = Label;
					Item.Position = Head + FVector2D(0.0, -R - 14.0 * Ui);
					Item.Color = WithAlpha(Style.Text, Dim);
					Item.bPlate = true;
					Item.Priority = (bSel || bHov) ? 150 : 60 + Marker.Priority;
					Item.bCanHide = !(bSel || bHov);
				}
			}

			FPickMarker& Pick = PickMarkers.AddDefaulted_GetRef();
			Pick.Marker = Marker;
			Pick.RoomId = RoomId;
			Pick.Screen = Head;
			Pick.Radius = R;
		}

		// Plan marks the player found.
		for (const FDeckMapStaticMark& Mark : M->StaticMarks)
		{
			if (Mark.bHiddenUntilRevealed && !Sub->IsMarkRevealed(Mark.Id))
			{
				continue;
			}
			const int32 Deck = M->Decks.IndexOfByPredicate([&Mark](const FDeckMapDeck& Dk) { return Dk.Id == Mark.DeckId; });
			if (Deck == INDEX_NONE || Deck > TopDeck)
			{
				continue;
			}
			const FVector2D S = Project(FVector(Mark.Location.X, Mark.Location.Y, DeckVisualZ(Deck) + 0.5), Center);
			const float R = 5.f * Ui;
			Pins.Quad(S + FVector2D(0, -R), S + FVector2D(R, 0), S + FVector2D(0, R), S + FVector2D(-R, 0), WithAlpha(Style.TextDim, 0.9f));
		}
	}

	// ---- Submit geometry.
	const int32 GeoLayer = LayerId + 1;
	if (Geo.Indices.Num() > 0)
	{
		FSlateDrawElement::MakeCustomVerts(OutDrawElements, GeoLayer, FSlateResourceHandle(), Geo.Verts, Geo.Indices, nullptr, 0, 0);
	}
	const int32 PinLayer = GeoLayer + 1;
	if (Pins.Indices.Num() > 0)
	{
		FSlateDrawElement::MakeCustomVerts(OutDrawElements, PinLayer, FSlateResourceHandle(), Pins.Verts, Pins.Indices, nullptr, 0, 0);
	}

	// ---- Text.
	const int32 PlateLayer = PinLayer + 1;
	const int32 TextLayer = PlateLayer + 1;
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();

	auto MakeFont = [&](bool bBold, float SizeScale)
	{
		return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", FMath::Max(6, FMath::RoundToInt(Style.FontSize * Ui * SizeScale)));
	};

	auto PaintText = [&](const FString& Text, const FVector2D& CenterPos, const FLinearColor& Color, bool bPlate, bool bBold, float SizeScale, bool bLeftAligned)
	{
		if (Text.IsEmpty())
		{
			return;
		}
		const FSlateFontInfo Font = MakeFont(bBold, SizeScale);
		const FVector2D TextSize = FVector2D(Measure->Measure(Text, Font));
		const FVector2D TopLeft = bLeftAligned ? CenterPos : CenterPos - TextSize * 0.5;
		if (bPlate)
		{
			const FVector2D Pad(5.0 * Ui, 2.0 * Ui);
			FSlateDrawElement::MakeBox(OutDrawElements, PlateLayer,
				AllottedGeometry.ToPaintGeometry(FVector2f(TextSize + Pad * 2.0), FSlateLayoutTransform(FVector2f(TopLeft - Pad))),
				&WhiteBrush, ESlateDrawEffect::None, WithAlpha(Style.Background, 0.82f));
		}
		FSlateDrawElement::MakeText(OutDrawElements, TextLayer,
			AllottedGeometry.ToPaintGeometry(FVector2f(TextSize), FSlateLayoutTransform(FVector2f(TopLeft))),
			Text, Font, ESlateDrawEffect::None, Color);
	};

	// Labels: highest priority first, hideable labels dropped when they overlap a placed one.
	Texts.StableSort([](const FTextItem& A, const FTextItem& B) { return A.Priority > B.Priority; });
	TArray<FBox2D> Placed;
	Placed.Reserve(Texts.Num());
	for (const FTextItem& Item : Texts)
	{
		if (Item.Text.IsEmpty())
		{
			continue;
		}
		const FVector2D Half = FVector2D(Measure->Measure(Item.Text, MakeFont(Item.bBold, Item.SizeScale))) * 0.5 + FVector2D(4.0 * Ui, 2.0 * Ui);
		const FBox2D Rect(Item.Position - Half, Item.Position + Half);
		if (Item.bCanHide)
		{
			bool bOverlaps = false;
			for (const FBox2D& Other : Placed)
			{
				if (Rect.Intersect(Other))
				{
					bOverlaps = true;
					break;
				}
			}
			if (bOverlaps)
			{
				continue;
			}
		}
		Placed.Add(Rect);
		PaintText(Item.Text, Item.Position, Item.Color, Item.bPlate, Item.bBold, Item.SizeScale, false);
	}

	// Title: map, focused deck.
	{
		FString Title = M->DisplayName.IsEmpty() ? M->GetName() : M->DisplayName.ToString();
		if (FocusedDeck != INDEX_NONE && M->Decks.IsValidIndex(FocusedDeck))
		{
			Title += TEXT("  \u00B7  ") + M->Decks[FocusedDeck].Name.ToString();
		}
		PaintText(Title.ToUpper(), FVector2D(Rail + 14.0 * Ui, 10.0 * Ui), Style.Text, false, true, 1.15f, true);
	}

	// Hover tooltip: room name, states, markers.
	if (!HoveredRoom.IsNone() && HoveredMarkerKey.IsEmpty())
	{
		if (const FDeckMapRoom* Room = M->FindRoom(HoveredRoom))
		{
			FString Tip = Room->Name.ToString();
			if (Sub)
			{
				const FDeckMapZoneState State = Sub->GetRoomState(*M, HoveredRoom);
				for (const FText& Note : State.Notes)
				{
					Tip += TEXT("\n") + Note.ToString();
				}
			}
			const int32 NumMarkers = GetMarkersInRoom(HoveredRoom).Num();
			if (NumMarkers > 0)
			{
				Tip += FString::Printf(TEXT("\n%d \u25CF"), NumMarkers);
			}
			if (!Room->DetailMap.IsNull())
			{
				Tip += TEXT("\n\u2192 \u2026");
			}
			PaintText(Tip, LastMouse + FVector2D(16.0 * Ui, 14.0 * Ui), Style.Text, true, false, 1.f, true);
		}
	}

	// Deck rail.
	if (Rail > 0.f)
	{
		const double RowH = 26.0 * Ui;
		const int32 Rows = M->Decks.Num() + 1;
		double Y = FMath::Max(40.0 * Ui, (Size.Y - Rows * RowH) * 0.5);
		auto Row = [&](int32 DeckIndex, const FString& Label)
		{
			const bool bOn = DeckIndex == FocusedDeck;
			const FSlateRect Rect(10.f * Ui, static_cast<float>(Y), Rail - 10.f * Ui, static_cast<float>(Y + RowH - 4.0 * Ui));
			FSlateDrawElement::MakeBox(OutDrawElements, PlateLayer,
				AllottedGeometry.ToPaintGeometry(FVector2f(Rect.GetSize()), FSlateLayoutTransform(FVector2f(Rect.GetTopLeft()))),
				&WhiteBrush, ESlateDrawEffect::None, bOn ? WithAlpha(Style.Accent, 0.22f) : WithAlpha(Style.Grid, 0.35f));
			if (bOn)
			{
				FSlateDrawElement::MakeBox(OutDrawElements, TextLayer,
					AllottedGeometry.ToPaintGeometry(FVector2f(3.f * Ui, Rect.GetSize().Y), FSlateLayoutTransform(FVector2f(Rect.GetTopLeft()))),
					&WhiteBrush, ESlateDrawEffect::None, Style.Accent);
			}
			PaintText(Label, FVector2D(Rect.Left + 10.0 * Ui, Rect.Top + 4.0 * Ui), bOn ? Style.Text : Style.TextDim, false, bOn, 0.95f, true);
			FPickDeck& Pick = PickDecks.AddDefaulted_GetRef();
			Pick.Deck = DeckIndex;
			Pick.Rect = Rect;
			Y += RowH;
		};

		Row(INDEX_NONE, Style.GetAllDecksLabel().ToString());
		Y += 6.0 * Ui;
		for (int32 d = M->Decks.Num() - 1; d >= 0; --d)
		{
			FString Label = M->Decks[d].Name.IsEmpty() ? M->Decks[d].Id.ToString() : M->Decks[d].Name.ToString();
			if (d == PlayerDeck)
			{
				Label = TEXT("\u25B6 ") + Label;
			}
			Row(d, Label);
		}
	}

	return TextLayer + 1;
}
