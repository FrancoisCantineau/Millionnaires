#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DeckMapTypes.h"
#include "DeckMapView.generated.h"

class SDeckMapView;
class UDeckMapDefinition;

/** Colours and feel of a map view. */
USTRUCT(BlueprintType)
struct DECKMAP_API FDeckMapStyle
{
	GENERATED_BODY()

	FDeckMapStyle()
	{
		MarkerColors.Add(TEXT("Objective"), FLinearColor(1.f, 0.78f, 0.18f));
		MarkerColors.Add(TEXT("Offer"), FLinearColor(0.40f, 0.78f, 1.f));
		MarkerColors.Add(TEXT("Team"), FLinearColor(0.35f, 1.f, 0.55f));
		MarkerColors.Add(TEXT("Crew"), FLinearColor(0.88f, 0.60f, 1.f));
		MarkerColors.Add(TEXT("Danger"), FLinearColor(1.f, 0.30f, 0.22f));
		MarkerColors.Add(TEXT("Item"), FLinearColor(0.90f, 0.90f, 0.90f));
		MarkerColors.Add(TEXT("Info"), FLinearColor(0.70f, 0.80f, 0.90f));
		MarkerColors.Add(TEXT("Return"), FLinearColor(0.30f, 0.95f, 0.65f));
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor Background = FLinearColor(0.012f, 0.022f, 0.035f, 1.f);

	/** Floor grid under the decks. Alpha 0 = no grid. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor Grid = FLinearColor(0.25f, 0.55f, 0.75f, 0.07f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor Text = FLinearColor(0.86f, 0.94f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor TextDim = FLinearColor(0.45f, 0.56f, 0.66f, 1.f);

	/** Selection, hover, focused deck. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor Accent = FLinearColor(0.35f, 0.95f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor Route = FLinearColor(0.30f, 1.f, 0.55f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor Player = FLinearColor(0.30f, 0.90f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor Alert = FLinearColor(1.f, 0.22f, 0.16f, 1.f);

	/** Rooms without power. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor PowerOff = FLinearColor(0.07f, 0.08f, 0.10f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor Danger = FLinearColor(1.f, 0.42f, 0.08f, 1.f);

	/** Marker colour per marker Kind. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	TMap<FName, FLinearColor> MarkerColors;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor DefaultMarkerColor = FLinearColor(0.85f, 0.9f, 1.f, 1.f);

	/** Rooms of the focused (or every) deck. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decks", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RoomOpacity = 0.92f;

	/** Decks below the focused one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decks", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LowerDeckOpacity = 0.28f;

	/** Decks above the focused one (outline only). 0 = hidden. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decks", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float UpperDeckOpacity = 0.10f;

	/** Extra space between decks, metres (an exploded view: every floor readable). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decks", meta = (ClampMin = "0.0"))
	float ExplodeGap = 12.f;

	/** Real deck spacing multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decks", meta = (ClampMin = "0.0"))
	float VerticalScale = 1.f;

	/** List of decks on the left, clickable. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decks")
	bool bShowDeckRail = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float DefaultYaw = -28.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (ClampMin = "10.0", ClampMax = "90.0"))
	float DefaultPitch = 52.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (ClampMin = "5.0", ClampMax = "90.0"))
	float MinPitch = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (ClampMin = "5.0", ClampMax = "90.0"))
	float MaxPitch = 90.f;

	/** How fast the camera follows (higher = snappier). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (ClampMin = "0.5"))
	float CameraSmoothing = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text", meta = (ClampMin = "6"))
	int32 FontSize = 11;

	/** Room names are written when the room is at least this big on screen (pixels). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text", meta = (ClampMin = "0.0"))
	float LabelMinScreenSize = 60.f;

	/** Write every room name on the focused deck, or only hovered / selected / big ones. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	bool bLabelAllRooms = true;

	/** Draw the links (doors, ladders...) of the selected room. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	bool bShowLinksOfSelection = true;

	/** Deck rail entry that shows every deck. Empty = game text DeckMap.AllDecks ("All decks"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FText AllDecksLabel;

	/** AllDecksLabel, or the game's / default label when it is empty. */
	FText GetAllDecksLabel() const;

	/** Global scale of pins, lines and text (a world screen seen from afar wants bigger). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text", meta = (ClampMin = "0.25"))
	float UIScale = 1.f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDeckMapViewRoomEvent, const FDeckMapRoomRef&, Room);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDeckMapViewMarkerEvent, const FDeckMapMarker&, Marker);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDeckMapViewDeckEvent, int32, DeckIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDeckMapViewMapEvent, UDeckMapDefinition*, Map);

/**
 * The 3D map widget: decks stacked and pulled apart, rooms as extruded shapes, the player, the
 * route to the current target, markers and zone states from UDeckMapSubsystem. Drawn by Slate
 * (no material, no render target), so it works in any UMG screen, a world widget included.
 *
 * Mouse: left drag = orbit, right/middle drag = pan, wheel = zoom, click = select (click the
 * selected room again to open its detail map), click a deck name = focus that deck.
 * Without a mouse (world screen): Orbit / Zoom / Pan / FocusDeckUp / CycleSelection / Confirm.
 */
UCLASS(meta = (DisplayName = "Deck Map View"))
class DECKMAP_API UDeckMapView : public UWidget
{
	GENERATED_BODY()

public:
	UDeckMapView();

	/** Map shown first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map")
	TObjectPtr<UDeckMapDefinition> Map;

	/** Deck focused at start (index from the bottom). -1 = every deck. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map")
	int32 InitialDeck = -1;

	/** At start, focus the deck where the player is (when the player is on this map). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map")
	bool bFocusPlayerDeckAtStart = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map")
	bool bShowPlayer = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map")
	bool bShowRoute = true;

	/** Marker sources not shown here (e.g. "Dispatch" on the FPS screen). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map")
	TArray<FName> HiddenMarkerSources;

	/** Clicking the selected room again opens its detail map. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map")
	bool bOpenDetailMapsOnClick = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck Map")
	FDeckMapStyle Style;

	UPROPERTY(BlueprintAssignable, Category = "Deck Map")
	FDeckMapViewRoomEvent OnRoomClicked;

	UPROPERTY(BlueprintAssignable, Category = "Deck Map")
	FDeckMapViewRoomEvent OnSelectionChanged;

	UPROPERTY(BlueprintAssignable, Category = "Deck Map")
	FDeckMapViewMarkerEvent OnMarkerClicked;

	UPROPERTY(BlueprintAssignable, Category = "Deck Map")
	FDeckMapViewDeckEvent OnFocusedDeckChanged;

	UPROPERTY(BlueprintAssignable, Category = "Deck Map")
	FDeckMapViewMapEvent OnMapChanged;

	// ---------------------------------------------------------------------------------------
	// Maps

	/** Shows another map (clears the detail stack). */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void SetMap(UDeckMapDefinition* NewMap);

	/** Opens a detail map on top of the current one (Back returns). */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void OpenDetailMap(UDeckMapDefinition* DetailMap);

	/** Back to the previous map. False if already at the first one. */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	bool Back();

	UFUNCTION(BlueprintPure, Category = "Deck Map")
	UDeckMapDefinition* GetCurrentMap() const;

	// ---------------------------------------------------------------------------------------
	// Decks and camera

	/** -1 = every deck. */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void FocusDeck(int32 DeckIndex);

	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void FocusDeckUp();

	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void FocusDeckDown();

	/** Every deck <-> the deck of the selection (or the player). */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void ToggleAllDecks();

	UFUNCTION(BlueprintPure, Category = "Deck Map")
	int32 GetFocusedDeck() const;

	UFUNCTION(BlueprintPure, Category = "Deck Map")
	FText GetFocusedDeckName() const;

	/** Degrees. */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void Orbit(float DeltaYaw, float DeltaPitch);

	/** > 1 = closer. */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void Zoom(float Factor);

	/** Screen pixels. */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void Pan(FVector2D ScreenDelta);

	/** Frames the visible decks with the default angle. */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void ResetCamera();

	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void FocusPlayer();

	// ---------------------------------------------------------------------------------------
	// Selection

	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void SelectRoom(FName RoomId, bool bFocusDeck = true);

	/** Selects the best room of a zone. */
	UFUNCTION(BlueprintCallable, Category = "Deck Map", meta = (Categories = "Zone"))
	void SelectZone(FGameplayTag Zone);

	UFUNCTION(BlueprintPure, Category = "Deck Map")
	FDeckMapRoomRef GetSelectedRoom() const;

	/** Markers standing in the selected room. */
	UFUNCTION(BlueprintPure, Category = "Deck Map")
	TArray<FDeckMapMarker> GetSelectedRoomMarkers() const;

	/** Selects the next (Direction > 0) or previous marker shown on this map. */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void CycleSelection(int32 Direction = 1);

	/** "Click" the selection: the selected marker if any, else the selected room. */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	void ConfirmSelection();

	/** Markers that can be placed on the current map (filtered by HiddenMarkerSources). */
	UFUNCTION(BlueprintPure, Category = "Deck Map")
	TArray<FDeckMapMarker> GetVisibleMarkers() const;

	/** Route from the player to the current target on this map. */
	UFUNCTION(BlueprintPure, Category = "Deck Map")
	TArray<FDeckMapRoomRef> GetRoute() const;

	/** Room where the player is on this map (invalid if not on it). */
	UFUNCTION(BlueprintPure, Category = "Deck Map")
	FDeckMapRoomRef GetPlayerRoom() const;

	//~ UWidget
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void HandleRoomClicked(FName RoomId, bool bWasSelected);
	void HandleMarkerClicked(const FDeckMapMarker& Marker);
	void HandleSelectionChanged(FName RoomId);
	void HandleDeckChanged(int32 DeckIndex);
	void ApplyMap(UDeckMapDefinition* NewMap, bool bFocusPlayer);

	TSharedPtr<SDeckMapView> MyMapView;

	/** Maps opened on top of Map (detail maps). Last = shown. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UDeckMapDefinition>> MapStack;

	bool bStartFocusDone = false;
};
