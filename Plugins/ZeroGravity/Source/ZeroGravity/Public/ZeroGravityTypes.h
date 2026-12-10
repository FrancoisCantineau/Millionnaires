#pragma once

#include "CoreMinimal.h"
#include "ZeroGravityTypes.generated.h"

/** Gravity of an area. Ordered from mildest to worst: when several sources set an area, the worst wins. */
UENUM(BlueprintType)
enum class EZeroGravityState : uint8
{
	/** Gravity as usual. */
	Normal,
	/** Gravity cuts out and slams back at random (timings on the volume), with a warning before it returns. */
	Unstable,
	/** No gravity at all. */
	Off
};

/** How a character's body reacts once its area is weightless. */
UENUM(BlueprintType)
enum class EZeroGravityResponse : uint8
{
	/** Floats: pushes off surfaces, grabs, drifts (player), or swims clumsily toward its goal (AI). */
	Float,
	/** Stays stuck to the floor as if nothing happened (claws, magnetic boots) and can leap across the room. */
	Cling
};

namespace ZeroGravity
{
	/** Gravity scale at or below which an area counts as weightless (bodies float, objects drift). */
	constexpr float WeightlessScale = 0.2f;
}
