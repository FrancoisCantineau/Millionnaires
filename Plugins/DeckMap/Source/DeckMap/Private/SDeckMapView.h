#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "DeckMapGeometry.h"
#include "DeckMapTypes.h"
#include "DeckMapView.h"
#include "Rendering/RenderingCommon.h"
#include "Widgets/SLeafWidget.h"

class UDeckMapDefinition;
class UDeckMapSubsystem;

DECLARE_DELEGATE_TwoParams(FOnDeckMapRoomClicked, FName /*RoomId*/, bool /*bWasSelected*/);
DECLARE_DELEGATE_OneParam(FOnDeckMapMarkerClicked, const FDeckMapMarker&);
DECLARE_DELEGATE_OneParam(FOnDeckMapSelection, FName /*RoomId*/);
DECLARE_DELEGATE_OneParam(FOnDeckMapDeck, int32 /*DeckIndex*/);

/**
 * Slate side of UDeckMapView. Orthographic 3D: plan (X right, Y down) rotated by Yaw, tilted by
 * Pitch, decks stacked with ExplodeGap. Everything geometric goes into one custom-verts batch in
 * painter's order (decks bottom to top, rooms far to near), pins and text on layers above.
 */
class SDeckMapView : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SDeckMapView) {}
		SLATE_EVENT(FOnDeckMapRoomClicked, OnRoomClicked)
		SLATE_EVENT(FOnDeckMapMarkerClicked, OnMarkerClicked)
		SLATE_EVENT(FOnDeckMapSelection, OnSelectionChanged)
		SLATE_EVENT(FOnDeckMapDeck, OnFocusedDeckChanged)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	// Data
	void SetMap(UDeckMapDefinition* InMap);
	void SetSubsystem(UDeckMapSubsystem* InSubsystem);
	void SetStyle(const FDeckMapStyle& InStyle);
	void SetOptions(bool bInShowPlayer, bool bInShowRoute, const TArray<FName>& InHiddenSources);

	// Decks and camera
	void FocusDeck(int32 DeckIndex, bool bReframe = true);
	int32 GetFocusedDeck() const { return FocusedDeck; }
	void Orbit(float DeltaYaw, float DeltaPitch);
	void Zoom(float Factor);
	void Pan(const FVector2D& ScreenDelta);
	void ResetCamera(bool bSnap);
	void FocusOn(const FVector& MapPoint);

	// Selection
	void SelectRoom(FName RoomId, bool bFocusDeck);
	FName GetSelectedRoom() const { return SelectedRoom; }
	void CycleSelection(int32 Direction);
	void ConfirmSelection();
	TArray<FDeckMapMarker> GetVisibleMarkers() const;
	TArray<FDeckMapMarker> GetMarkersInRoom(FName RoomId) const;

	/** Player's map position (plan + deck). False if the player is not on this map. */
	bool GetPlayerOnMap(FVector2D& OutPlan, int32& OutDeck, float& OutYaw) const;

	//~ SWidget
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual bool SupportsKeyboardFocus() const override { return false; }

private:
	struct FCamera
	{
		double Yaw = -28.0;
		double Pitch = 52.0;
		double Zoom = 4.0; // pixels per metre
		FVector Focus = FVector::ZeroVector;
	};

	/** What was drawn last frame, for picking. */
	struct FPickRoom
	{
		FName RoomId;
		int32 Deck = INDEX_NONE;
		TArray<FVector2D> Loop;   // screen polygon (outer, or the closed loop of an arc)
		TArray<FVector2D> Hole;   // ring hole
	};
	struct FPickMarker
	{
		FDeckMapMarker Marker;
		FName RoomId;
		FVector2D Screen;
		float Radius = 10.f;
	};
	struct FPickDeck
	{
		int32 Deck = INDEX_NONE;
		FSlateRect Rect;
	};

	/** Painter helpers (all positions in local widget space). */
	struct FPainter
	{
		TArray<FSlateVertex> Verts;
		TArray<SlateIndex> Indices;
		FSlateRenderTransform Transform;

		void Tri(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Color);
		void Quad(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D, const FLinearColor& Color);
		void Line(const FVector2D& A, const FVector2D& B, float Thickness, const FLinearColor& Color);
		void Polyline(const TArray<FVector2D>& Points, bool bClosed, float Thickness, const FLinearColor& Color);
		void ConvexFan(const TArray<FVector2D>& Points, const FLinearColor& Color);
		void Disc(const FVector2D& Center, float Radius, const FLinearColor& Color, int32 Segments = 16);
		void Ringline(const FVector2D& Center, float Radius, float Thickness, const FLinearColor& Color, int32 Segments = 24);
	};

	struct FTextItem
	{
		FString Text;
		FVector2D Position; // centre
		FLinearColor Color;
		bool bPlate = true;
		bool bBold = false;
		float SizeScale = 1.f;
		// Higher priority labels are placed first; a label that may hide is skipped when it
		// overlaps one already placed (keeps dense maps readable).
		int32 Priority = 0;
		bool bCanHide = false;
	};

	// Projection
	void GetDefaultAngles(double& OutYaw, double& OutPitch) const;
	double DeckVisualZ(int32 DeckIndex) const;
	FVector2D Project(const FVector& P, const FVector2D& Center) const;
	double Depth(const FVector& P) const;
	FVector2D RotateDir(const FVector2D& PlanDir) const;
	int32 VisibleTopDeck() const;
	float DeckOpacity(int32 DeckIndex) const;
	bool IsRoomShown(const FDeckMapRoom& Room) const;
	float RoomHeight(const FDeckMapRoom& Room) const;
	FLinearColor MarkerColor(const FDeckMapMarker& Marker) const;
	void ComputeBounds(FBox& OutBox) const;
	void Notify(FName OldSelection);

	void PaintRoom(FPainter& P, const FDeckMapRoom& Room, int32 DeckIndex, const FVector2D& Center, float Opacity,
		bool bGhost, double Time, TArray<FTextItem>& Texts) const;

	TWeakObjectPtr<UDeckMapDefinition> Map;
	TWeakObjectPtr<UDeckMapSubsystem> Subsystem;
	FDeckMapStyle Style;
	bool bShowPlayer = true;
	bool bShowRoute = true;
	TArray<FName> HiddenSources;

	double CurrentTime = 0.0;

	FCamera Current;
	FCamera Target;
	bool bNeedsFraming = true;
	bool bHasSize = false;

	int32 FocusedDeck = INDEX_NONE;
	FName SelectedRoom;
	FName HoveredRoom;
	int32 SelectedMarkerIndex = INDEX_NONE; // in GetVisibleMarkers()
	FString SelectedMarkerKey;
	FString HoveredMarkerKey;

	// Mouse
	bool bLeftDown = false;
	bool bRightDown = false;
	bool bDragged = false;
	FVector2D PressPosition = FVector2D::ZeroVector;
	FVector2D LastMouse = FVector2D::ZeroVector;

	// Last paint, for picking
	mutable TArray<FPickRoom> PickRooms;
	mutable TArray<FPickMarker> PickMarkers;
	mutable TArray<FPickDeck> PickDecks;
	mutable FVector2D LastSize = FVector2D(800.0, 450.0);

	FSlateColorBrush WhiteBrush = FSlateColorBrush(FLinearColor::White);

	FOnDeckMapRoomClicked OnRoomClicked;
	FOnDeckMapMarkerClicked OnMarkerClicked;
	FOnDeckMapSelection OnSelectionChanged;
	FOnDeckMapDeck OnFocusedDeckChanged;
};
