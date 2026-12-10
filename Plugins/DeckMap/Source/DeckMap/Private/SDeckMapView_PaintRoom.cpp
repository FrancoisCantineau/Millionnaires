// SDeckMapView: painting one room.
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
	const FLinearColor Edge = DeckMapViewPrivate::WithAlpha(FMath::Lerp(Base, FLinearColor::White, 0.35f), FMath::Min(1.f, Opacity * 1.1f));

	if (bGhost || bOutlineOnly)
	{
		// Decks above the focused one / voids: outline only.
		const FLinearColor Ghost = DeckMapViewPrivate::WithAlpha(Edge, bGhost ? Opacity : Opacity * 0.6f);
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
		const FLinearColor C = DeckMapViewPrivate::WithAlpha(DeckMapViewPrivate::Scale(Base, Shade), Opacity);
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
	const FLinearColor TopColor = DeckMapViewPrivate::WithAlpha(DeckMapViewPrivate::Scale(Base, 0.52f), Opacity);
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
		EdgeColor = DeckMapViewPrivate::WithAlpha(Style.Alert, FMath::Lerp(0.45f, 1.f, Pulse) * FMath::Max(Opacity, 0.5f));
		EdgeWidth = 2.6f * Ui;
	}
	if (bSelected)
	{
		EdgeColor = DeckMapViewPrivate::WithAlpha(Style.Accent, 1.f);
		EdgeWidth = 2.8f * Ui;
	}
	else if (bHovered)
	{
		EdgeColor = DeckMapViewPrivate::WithAlpha(Style.Accent, 0.8f);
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
		const FLinearColor Cross = DeckMapViewPrivate::WithAlpha(Style.Alert, 0.7f * Opacity);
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
