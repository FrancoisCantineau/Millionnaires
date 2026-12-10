#pragma once

#include "CoreMinimal.h"
#include "DeckMapTypes.h"

/**
 * Outline of a room in plan metres (rotation applied, same formulas as the plan editor).
 * Solid shapes: Outer is a convex loop. Bands (Ring, Arc): Outer and Inner have the same number of
 * points, point i of one facing point i of the other; a Ring wraps around, an Arc does not.
 */
struct DECKMAP_API FDeckMapOutline
{
	TArray<FVector2D> Outer;
	TArray<FVector2D> Inner;
	bool bBand = false;
	bool bClosed = true;

	bool IsValid() const { return Outer.Num() >= 3 || (bBand && Outer.Num() >= 2); }
};

namespace DeckMapGeometry
{
	/** Builds the outline of a room. Segments = points for a full ellipse (fewer for small rooms). */
	DECKMAP_API void BuildOutline(const FDeckMapRoom& Room, FDeckMapOutline& Out, int32 Segments = 40);

	/** Point (plan metres) inside the room's floor. */
	DECKMAP_API bool ContainsPoint(const FDeckMapOutline& Outline, const FVector2D& Point);

	/** Where to put a label, a marker or a route point (on the floor, not in a ring's hole). */
	DECKMAP_API FVector2D GetAnchor(const FDeckMapRoom& Room, const FDeckMapOutline& Outline);

	/** Plain even-odd test on a closed polygon. */
	DECKMAP_API bool PolygonContains(const TArray<FVector2D>& Polygon, const FVector2D& Point);

	DECKMAP_API EDeckMapShape ShapeFromString(const FString& Shape);
}
