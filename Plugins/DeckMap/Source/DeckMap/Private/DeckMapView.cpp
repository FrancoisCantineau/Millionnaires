#include "DeckMapView.h"
#include "Text/GameTextSettings.h"

#include "DeckMapDefinition.h"
#include "DeckMapSubsystem.h"
#include "SDeckMapView.h"

#define LOCTEXT_NAMESPACE "DeckMap"

FText FDeckMapStyle::GetAllDecksLabel() const
{
	return AllDecksLabel.IsEmpty() ? GameText::Get(TEXT("DeckMap.AllDecks"), LOCTEXT("AllDecks", "All decks")) : AllDecksLabel;
}

UDeckMapView::UDeckMapView()
{
	SetClipping(EWidgetClipping::ClipToBounds);
}

TSharedRef<SWidget> UDeckMapView::RebuildWidget()
{
	MyMapView = SNew(SDeckMapView)
		.OnRoomClicked(FOnDeckMapRoomClicked::CreateUObject(this, &UDeckMapView::HandleRoomClicked))
		.OnMarkerClicked(FOnDeckMapMarkerClicked::CreateUObject(this, &UDeckMapView::HandleMarkerClicked))
		.OnSelectionChanged(FOnDeckMapSelection::CreateUObject(this, &UDeckMapView::HandleSelectionChanged))
		.OnFocusedDeckChanged(FOnDeckMapDeck::CreateUObject(this, &UDeckMapView::HandleDeckChanged));
	return MyMapView.ToSharedRef();
}

void UDeckMapView::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyMapView.Reset();
}

#if WITH_EDITOR
const FText UDeckMapView::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Deck Map");
}
#endif

void UDeckMapView::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (!MyMapView.IsValid())
	{
		return;
	}
	MyMapView->SetStyle(Style);
	MyMapView->SetOptions(bShowPlayer, bShowRoute, HiddenMarkerSources);
	MyMapView->SetSubsystem(UDeckMapSubsystem::Get(this));

	UDeckMapDefinition* Shown = GetCurrentMap();
	MyMapView->SetMap(Shown);
	if (!bStartFocusDone && Shown)
	{
		ApplyMap(Shown, bFocusPlayerDeckAtStart);
		bStartFocusDone = true;
	}
}

// ---------------------------------------------------------------------------------------------
// Maps

UDeckMapDefinition* UDeckMapView::GetCurrentMap() const
{
	return MapStack.Num() > 0 ? MapStack.Last().Get() : Map.Get();
}

void UDeckMapView::ApplyMap(UDeckMapDefinition* NewMap, bool bFocusPlayer)
{
	if (!MyMapView.IsValid())
	{
		return;
	}
	MyMapView->SetSubsystem(UDeckMapSubsystem::Get(this));
	MyMapView->SetMap(NewMap);

	int32 Deck = NewMap && NewMap->Decks.IsValidIndex(InitialDeck) ? InitialDeck : INDEX_NONE;
	if (bFocusPlayer && NewMap)
	{
		FVector2D Plan;
		int32 PlayerDeck = INDEX_NONE;
		float Yaw = 0.f;
		if (MyMapView->GetPlayerOnMap(Plan, PlayerDeck, Yaw) && NewMap->Decks.Num() > 1)
		{
			Deck = PlayerDeck;
		}
	}
	MyMapView->FocusDeck(Deck, true);
	OnMapChanged.Broadcast(NewMap);
}

void UDeckMapView::SetMap(UDeckMapDefinition* NewMap)
{
	Map = NewMap;
	MapStack.Reset();
	ApplyMap(NewMap, bFocusPlayerDeckAtStart);
}

void UDeckMapView::OpenDetailMap(UDeckMapDefinition* DetailMap)
{
	if (!DetailMap || DetailMap == GetCurrentMap())
	{
		return;
	}
	MapStack.Add(DetailMap);
	ApplyMap(DetailMap, true);
}

bool UDeckMapView::Back()
{
	if (MapStack.Num() == 0)
	{
		return false;
	}
	MapStack.Pop();
	ApplyMap(GetCurrentMap(), false);
	return true;
}

// ---------------------------------------------------------------------------------------------
// Decks and camera

void UDeckMapView::FocusDeck(int32 DeckIndex)
{
	if (MyMapView.IsValid())
	{
		MyMapView->FocusDeck(DeckIndex, true);
	}
}

void UDeckMapView::FocusDeckUp()
{
	const UDeckMapDefinition* Current = GetCurrentMap();
	if (!MyMapView.IsValid() || !Current || Current->Decks.Num() == 0)
	{
		return;
	}
	const int32 Deck = MyMapView->GetFocusedDeck();
	MyMapView->FocusDeck(Deck == INDEX_NONE ? Current->Decks.Num() - 1 : FMath::Min(Deck + 1, Current->Decks.Num() - 1), true);
}

void UDeckMapView::FocusDeckDown()
{
	const UDeckMapDefinition* Current = GetCurrentMap();
	if (!MyMapView.IsValid() || !Current || Current->Decks.Num() == 0)
	{
		return;
	}
	const int32 Deck = MyMapView->GetFocusedDeck();
	MyMapView->FocusDeck(Deck == INDEX_NONE ? 0 : FMath::Max(Deck - 1, 0), true);
}

void UDeckMapView::ToggleAllDecks()
{
	if (!MyMapView.IsValid())
	{
		return;
	}
	if (MyMapView->GetFocusedDeck() != INDEX_NONE)
	{
		MyMapView->FocusDeck(INDEX_NONE, true);
		return;
	}
	const FDeckMapRoomRef Selected = GetSelectedRoom();
	if (Selected.IsValid())
	{
		MyMapView->FocusDeck(Selected.DeckIndex, true);
		return;
	}
	FVector2D Plan;
	int32 PlayerDeck = INDEX_NONE;
	float Yaw = 0.f;
	MyMapView->FocusDeck(MyMapView->GetPlayerOnMap(Plan, PlayerDeck, Yaw) ? PlayerDeck : 0, true);
}

int32 UDeckMapView::GetFocusedDeck() const
{
	return MyMapView.IsValid() ? MyMapView->GetFocusedDeck() : INDEX_NONE;
}

FText UDeckMapView::GetFocusedDeckName() const
{
	const UDeckMapDefinition* Current = GetCurrentMap();
	const int32 Deck = GetFocusedDeck();
	if (Current && Current->Decks.IsValidIndex(Deck))
	{
		return Current->Decks[Deck].Name;
	}
	return Style.GetAllDecksLabel();
}

void UDeckMapView::Orbit(float DeltaYaw, float DeltaPitch)
{
	if (MyMapView.IsValid())
	{
		MyMapView->Orbit(DeltaYaw, DeltaPitch);
	}
}

void UDeckMapView::Zoom(float Factor)
{
	if (MyMapView.IsValid())
	{
		MyMapView->Zoom(Factor);
	}
}

void UDeckMapView::Pan(FVector2D ScreenDelta)
{
	if (MyMapView.IsValid())
	{
		MyMapView->Pan(ScreenDelta);
	}
}

void UDeckMapView::ResetCamera()
{
	if (MyMapView.IsValid())
	{
		MyMapView->ResetCamera(false);
	}
}

void UDeckMapView::FocusPlayer()
{
	if (!MyMapView.IsValid())
	{
		return;
	}
	const FDeckMapRoomRef Room = GetPlayerRoom();
	if (Room.IsValid())
	{
		MyMapView->SelectRoom(Room.RoomId, true);
		if (MyMapView->GetFocusedDeck() != Room.DeckIndex && GetCurrentMap() && GetCurrentMap()->Decks.Num() > 1)
		{
			MyMapView->FocusDeck(Room.DeckIndex, true);
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Selection

void UDeckMapView::SelectRoom(FName RoomId, bool bFocusDeck)
{
	if (MyMapView.IsValid())
	{
		MyMapView->SelectRoom(RoomId, bFocusDeck);
	}
}

void UDeckMapView::SelectZone(FGameplayTag Zone)
{
	const UDeckMapDefinition* Current = GetCurrentMap();
	if (Current)
	{
		SelectRoom(Current->FindRoomForZone(Zone), true);
	}
}

FDeckMapRoomRef UDeckMapView::GetSelectedRoom() const
{
	FDeckMapRoomRef Ref;
	const UDeckMapDefinition* Current = GetCurrentMap();
	if (Current && MyMapView.IsValid())
	{
		Current->GetRoomRef(MyMapView->GetSelectedRoom(), Ref);
	}
	return Ref;
}

TArray<FDeckMapMarker> UDeckMapView::GetSelectedRoomMarkers() const
{
	return MyMapView.IsValid() ? MyMapView->GetMarkersInRoom(MyMapView->GetSelectedRoom()) : TArray<FDeckMapMarker>();
}

void UDeckMapView::CycleSelection(int32 Direction)
{
	if (MyMapView.IsValid())
	{
		MyMapView->CycleSelection(Direction);
	}
}

void UDeckMapView::ConfirmSelection()
{
	if (MyMapView.IsValid())
	{
		MyMapView->ConfirmSelection();
	}
}

TArray<FDeckMapMarker> UDeckMapView::GetVisibleMarkers() const
{
	return MyMapView.IsValid() ? MyMapView->GetVisibleMarkers() : TArray<FDeckMapMarker>();
}

TArray<FDeckMapRoomRef> UDeckMapView::GetRoute() const
{
	const UDeckMapSubsystem* Sub = UDeckMapSubsystem::Get(this);
	return Sub ? Sub->ComputeRoute(GetCurrentMap()) : TArray<FDeckMapRoomRef>();
}

FDeckMapRoomRef UDeckMapView::GetPlayerRoom() const
{
	FDeckMapRoomRef Ref;
	const UDeckMapSubsystem* Sub = UDeckMapSubsystem::Get(this);
	UDeckMapDefinition* Current = GetCurrentMap();
	if (Sub && Current)
	{
		Current->GetRoomRef(Sub->GetPlayerRoom(Current), Ref);
	}
	return Ref;
}

// ---------------------------------------------------------------------------------------------
// Slate events

void UDeckMapView::HandleRoomClicked(FName RoomId, bool bWasSelected)
{
	UDeckMapDefinition* Current = GetCurrentMap();
	FDeckMapRoomRef Ref;
	if (!Current || !Current->GetRoomRef(RoomId, Ref))
	{
		return;
	}
	OnRoomClicked.Broadcast(Ref);
	if (UDeckMapSubsystem* Sub = UDeckMapSubsystem::Get(this))
	{
		Sub->NotifyRoomClicked(Current, Ref);
	}

	if (bWasSelected && bOpenDetailMapsOnClick)
	{
		if (const FDeckMapRoom* Room = Current->FindRoom(RoomId))
		{
			if (UDeckMapDefinition* Detail = Room->DetailMap.LoadSynchronous())
			{
				OpenDetailMap(Detail);
			}
		}
	}
}

void UDeckMapView::HandleMarkerClicked(const FDeckMapMarker& Marker)
{
	OnMarkerClicked.Broadcast(Marker);
	if (UDeckMapSubsystem* Sub = UDeckMapSubsystem::Get(this))
	{
		Sub->NotifyMarkerClicked(Marker);
	}
}

void UDeckMapView::HandleSelectionChanged(FName RoomId)
{
	OnSelectionChanged.Broadcast(GetSelectedRoom());
}

void UDeckMapView::HandleDeckChanged(int32 DeckIndex)
{
	OnFocusedDeckChanged.Broadcast(DeckIndex);
}

#undef LOCTEXT_NAMESPACE
