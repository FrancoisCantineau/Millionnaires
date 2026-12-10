// SDeckMapView: painter, setup, geometry, camera.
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
	const double AvailW = FMath::Max(LastSize.X - (Style.bShowDeckRail ? DeckMapViewPrivate::RailWidth * Style.UIScale : 0.f), 100.0);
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
