// SDeckMapView: OnPaint (decks, links, route, markers, rail, texts).
#include "SDeckMapView.h"
#include "SDeckMapViewPrivate.h"

#include "DeckMapDefinition.h"
#include "DeckMapSubsystem.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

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

	const float Rail = Style.bShowDeckRail && M->Decks.Num() > 1 ? DeckMapViewPrivate::RailWidth * Ui : 0.f;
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
				Geo.Quad(C0, C1, C2, C3, DeckMapViewPrivate::WithAlpha(Style.Grid, PlateAlpha));
				Geo.Polyline({ C0, C1, C2, C3 }, true, 1.f * Ui, DeckMapViewPrivate::WithAlpha(Style.Grid, FMath::Min(1.f, PlateAlpha * 4.f)));

				// Grid lines every 10 m (or 50 m on big maps).
				const double Step = Bounds.GetSize().GetMax() > 300.0 ? 50.0 : 10.0;
				const FLinearColor GridLine = DeckMapViewPrivate::WithAlpha(Style.Grid, PlateAlpha * 1.5f);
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
			const FLinearColor C = bUsable ? DeckMapViewPrivate::WithAlpha(Style.Accent, 0.75f) : DeckMapViewPrivate::WithAlpha(Style.Alert, 0.6f);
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

			Pins.Polyline(Points, false, 9.f * Ui, DeckMapViewPrivate::WithAlpha(Style.Route, 0.16f));
			Pins.Polyline(Points, false, 3.2f * Ui, DeckMapViewPrivate::WithAlpha(Style.Route, 0.9f));
			for (const FVector2D& Pt : Points)
			{
				Pins.Disc(Pt, 2.4f * Ui, DeckMapViewPrivate::WithAlpha(Style.Route, 0.95f), 8);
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
					Pins.Disc(Points[i] + Seg * (T / Len), 2.f * Ui, DeckMapViewPrivate::WithAlpha(FLinearColor::White, 0.85f), 6);
					T += Spacing;
				}
				Offset = T - Len;
			}

			// Target ring.
			const float Pulse = static_cast<float>(FMath::Fmod(Time, 1.4) / 1.4);
			Pins.Ringline(Points.Last(), (6.f + 14.f * Pulse) * Ui, 2.f * Ui, DeckMapViewPrivate::WithAlpha(Style.Route, 1.f - Pulse));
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
		Pins.Ringline(S, R + 16.f * Ui * Pulse, 2.f * Ui, DeckMapViewPrivate::WithAlpha(Style.Player, 0.9f * (1.f - Pulse)));
		Pins.Disc(S, R * 0.9f, DeckMapViewPrivate::WithAlpha(Style.Background, 0.9f));
		Pins.Tri(S + Fwd * R * 1.3, S - Fwd * R * 0.7 + Side * R * 0.8, S - Fwd * R * 0.7 - Side * R * 0.8, DeckMapViewPrivate::WithAlpha(Style.Player, 1.f));
		Pins.Ringline(S, R, 1.6f * Ui, DeckMapViewPrivate::WithAlpha(Style.Player, 1.f));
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

			const FString Key = DeckMapViewPrivate::MarkerKey(Marker);
			const bool bSel = Key == SelectedMarkerKey;
			const bool bHov = Key == HoveredMarkerKey;
			const float Dim = (FocusedDeck != INDEX_NONE && Deck < FocusedDeck) ? 0.45f : 1.f;
			const FLinearColor C = DeckMapViewPrivate::WithAlpha(MarkerColor(Marker), Dim);
			const float R = (bSel ? 11.f : 9.f) * Ui;

			Pins.Line(Base, Head, 1.5f * Ui, DeckMapViewPrivate::WithAlpha(C, 0.8f * Dim));
			Pins.Disc(Base, 2.f * Ui, C, 6);
			if (Marker.bPulse)
			{
				const float Pulse = static_cast<float>(FMath::Fmod(Time + Count * 0.3, 1.2) / 1.2);
				Pins.Ringline(Head, R + 12.f * Ui * Pulse, 1.6f * Ui, DeckMapViewPrivate::WithAlpha(C, (1.f - Pulse) * Dim));
			}
			Pins.Disc(Head, R, C, 18);
			Pins.Disc(Head, R - 2.2f * Ui, DeckMapViewPrivate::WithAlpha(DeckMapViewPrivate::Scale(MarkerColor(Marker), 0.25f), Dim), 18);
			Pins.Ringline(Head, R + 1.f * Ui, (bSel || bHov) ? 2.2f * Ui : 1.f * Ui, DeckMapViewPrivate::WithAlpha(bSel ? Style.Accent : FLinearColor::White, (bSel || bHov) ? 1.f : 0.5f * Dim));

			FTextItem& Glyph = Texts.AddDefaulted_GetRef();
			Glyph.Text = Marker.Glyph.IsEmpty() ? FString(TEXT("\u2022")) : Marker.Glyph;
			Glyph.Position = Head;
			Glyph.Color = DeckMapViewPrivate::WithAlpha(MarkerColor(Marker), Dim);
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
					Item.Color = DeckMapViewPrivate::WithAlpha(Style.Text, Dim);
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
			Pins.Quad(S + FVector2D(0, -R), S + FVector2D(R, 0), S + FVector2D(0, R), S + FVector2D(-R, 0), DeckMapViewPrivate::WithAlpha(Style.TextDim, 0.9f));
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
				&WhiteBrush, ESlateDrawEffect::None, DeckMapViewPrivate::WithAlpha(Style.Background, 0.82f));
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
				&WhiteBrush, ESlateDrawEffect::None, bOn ? DeckMapViewPrivate::WithAlpha(Style.Accent, 0.22f) : DeckMapViewPrivate::WithAlpha(Style.Grid, 0.35f));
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
