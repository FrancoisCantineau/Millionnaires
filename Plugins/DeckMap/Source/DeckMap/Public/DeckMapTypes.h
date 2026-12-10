#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "DeckMapTypes.generated.h"

class UDeckMapDefinition;

/** Outline of a room, as drawn by the plan editor. Sizes are the room's bounding box. */
UENUM(BlueprintType)
enum class EDeckMapShape : uint8
{
	Rect,
	/** Rectangle with rounded corners. */
	Round,
	/** Rectangle with cut corners. */
	Chamfer,
	Ellipse,
	/** Elliptic band (a circular walkway around a well). Thickness = band width. */
	Ring,
	/** Part of an elliptic band (a curved corridor). Thickness = band width, Sweep = angle. */
	Arc
};

/** One room (or a whole section on an overview map). Plan units are metres. */
USTRUCT(BlueprintType)
struct DECKMAP_API FDeckMapRoom
{
	GENERATED_BODY()

	/** Unique in the map. Links and markers refer to it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room")
	FText Name;

	/** Free kind of place ("cabine", "coursive", "gare"...). Picks the colour (UDeckMapDefinition::TypeColors). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room")
	FName Type;

	/** Zones this room stands for. Markers and states sent to a zone light these rooms up.
	 *  Empty = the deck's DefaultZone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room", meta = (Categories = "Zone"))
	FGameplayTagContainer Zones;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Shape")
	EDeckMapShape Shape = EDeckMapShape::Rect;

	/** Top-left corner of the bounding box before rotation, in plan metres (X right, Y down = +Y world). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Shape")
	FVector2D Position = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Shape")
	FVector2D Size = FVector2D(10.0, 10.0);

	/** Degrees, clockwise on the plan, around the box centre. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Shape")
	float Rotation = 0.f;

	/** Band width for Ring and Arc. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Shape", meta = (ClampMin = "0.1"))
	float Thickness = 4.f;

	/** Angle of an Arc, degrees, centred on the top of the ellipse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Shape", meta = (ClampMin = "5", ClampMax = "359"))
	float Sweep = 90.f;

	/** Number of decks the room crosses, from its own deck upwards (atrium, lift shaft, stairs). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Shape", meta = (ClampMin = "1"))
	int32 Span = 1;

	/** Wall height on the map in metres. 0 = the definition's RoomHeight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Shape", meta = (ClampMin = "0.0"))
	float HeightOverride = 0.f;

	/** Not drawn until revealed (UDeckMapSubsystem::RevealRoom). Secret rooms of the plan. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room")
	bool bHiddenUntilRevealed = false;

	/** Step of the progression where the room opens (plan "stage"). -1 = none. Informative. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room")
	int32 Stage = -1;

	/** Another map that details this room (the overview's "Quartiers" opens the quarters map). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room")
	TSoftObjectPtr<UDeckMapDefinition> DetailMap;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room", meta = (MultiLine = true))
	FText Notes;

	FVector2D GetCenter() const { return Position + Size * 0.5; }
};

/** One floor of the map. */
USTRUCT(BlueprintType)
struct DECKMAP_API FDeckMapDeck
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck")
	FText Name;

	/** Floor height in metres (relative to the map origin). Decks are sorted by it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck")
	float FloorZ = 0.f;

	/** Zone of the rooms that have none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck", meta = (Categories = "Zone"))
	FGameplayTag DefaultZone;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deck", meta = (TitleProperty = "Id"))
	TArray<FDeckMapRoom> Rooms;
};

/** A way from one room to another. */
USTRUCT(BlueprintType)
struct DECKMAP_API FDeckMapLink
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Link")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Link")
	FName From;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Link")
	FName To;

	/** "porte", "passage", "raccourci", "conduit", "verrou", "secret", "metro", "eva"... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Link")
	FName Kind;

	/** Only From -> To (a one-way shortcut). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Link")
	bool bOneWay = false;
};

/** A fixed note of the plan (key, reward, lore, view...). */
USTRUCT(BlueprintType)
struct DECKMAP_API FDeckMapStaticMark
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mark")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mark")
	FName DeckId;

	/** Plan metres. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mark")
	FVector2D Location = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mark")
	FName Kind;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mark")
	FText Label;

	/** Only shown once revealed (UDeckMapSubsystem::RevealMark). Plan marks are design notes: hidden by default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mark")
	bool bHiddenUntilRevealed = true;
};

/** Where a marker or a route target stands. The first valid of Room, Zone, World location is used. */
USTRUCT(BlueprintType)
struct DECKMAP_API FDeckMapAnchor
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anchor")
	FName RoomId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anchor", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anchor")
	bool bUseWorldLocation = false;

	/** World position (cm), turned into the map through the definition's world origin. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anchor", meta = (EditCondition = "bUseWorldLocation"))
	FVector WorldLocation = FVector::ZeroVector;

	bool IsSet() const { return !RoomId.IsNone() || Zone.IsValid() || bUseWorldLocation; }
};

/** Something shown on the map: an objective, a team out on a mission, an offer, an item... */
USTRUCT(BlueprintType)
struct DECKMAP_API FDeckMapMarker
{
	GENERATED_BODY()

	/** Unique within its source. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marker")
	FName Id;

	/** Who pushed it ("Dispatch", "Mission"...). Filled by the subsystem. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Marker")
	FName Source;

	/** Free kind, used for the icon colour and filters: Objective, Offer, Team, Crew, Item, Danger, Info... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marker")
	FName Kind;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marker")
	FDeckMapAnchor Anchor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marker")
	FText Label;

	/** Second line (shown when selected or hovered). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marker")
	FText Detail;

	/** One or two characters drawn in the pin ("!", "?", "M"). Empty = a dot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marker")
	FString Glyph;

	/** Alpha 0 = the colour of the kind (FDeckMapStyle::MarkerColors). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marker")
	FLinearColor Color = FLinearColor(0.f, 0.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marker")
	bool bPulse = false;

	/** Higher is drawn on top and listed first. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marker")
	int32 Priority = 0;

	/** Free data for whoever handles the click (an offer id, a quest id...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marker")
	FString Payload;
};

/** Live state of a zone, pushed by bridges (power cut, alert, danger...). */
USTRUCT(BlueprintType)
struct DECKMAP_API FDeckMapZoneState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone State")
	bool bPowerOff = false;

	/** Something is wrong here (incident, fire, breach): red, pulsing outline. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone State")
	bool bAlert = false;

	/** Closed for now (sealed, locked): hatched, route avoids it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone State")
	bool bBlocked = false;

	/** 0..1, tints the room towards the danger colour. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone State", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Danger01 = 0.f;

	/** Lines shown in the room's info ("Coupure de courant", "Fuite"...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone State")
	TArray<FText> Notes;

	void MergeFrom(const FDeckMapZoneState& Other)
	{
		bPowerOff |= Other.bPowerOff;
		bAlert |= Other.bAlert;
		bBlocked |= Other.bBlocked;
		Danger01 = FMath::Max(Danger01, Other.Danger01);
		Notes.Append(Other.Notes);
	}
};

/** Where the player should go (drawn as a route from the player's room). */
USTRUCT(BlueprintType)
struct DECKMAP_API FDeckMapRouteTarget
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Route")
	FDeckMapAnchor Anchor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Route")
	FText Label;

	/** The highest priority target is followed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Route")
	int32 Priority = 0;
};

/** A room as returned to Blueprint (click, hover, route step). */
USTRUCT(BlueprintType)
struct DECKMAP_API FDeckMapRoomRef
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Room")
	FName RoomId;

	UPROPERTY(BlueprintReadOnly, Category = "Room")
	FText Name;

	UPROPERTY(BlueprintReadOnly, Category = "Room")
	FName Type;

	UPROPERTY(BlueprintReadOnly, Category = "Room")
	FGameplayTagContainer Zones;

	UPROPERTY(BlueprintReadOnly, Category = "Room")
	int32 DeckIndex = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "Room")
	FText DeckName;

	bool IsValid() const { return !RoomId.IsNone(); }
};
