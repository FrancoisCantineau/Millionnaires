#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CreatureSpotFinder.generated.h"

class AActor;
class APawn;
class ACreatureTerritoryVolume;

/** What makes a good spot for a creature (to hide, to ambush, to watch from). */
USTRUCT(BlueprintType)
struct CREATUREAI_API FCreatureSpotQuery
{
	GENERATED_BODY()

	/** Spots are searched around this point (usually the player). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spot")
	FVector Center = FVector::ZeroVector;

	/** Whose eyes to avoid (the player). Null = nobody. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spot")
	TObjectPtr<AActor> Viewer = nullptr;

	/** The creature looking for a spot (ignored by traces, used for path checks). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spot")
	TObjectPtr<APawn> Querier = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spot", meta = (ClampMin = "0.0"))
	float MinDistance = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spot", meta = (ClampMin = "0.0"))
	float MaxDistance = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spot", meta = (ClampMin = "1", ClampMax = "8"))
	int32 Rings = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spot", meta = (ClampMin = "4", ClampMax = "32"))
	int32 PointsPerRing = 12;

	/** A creature standing there must be invisible to the viewer right now (out of view, behind a
	 *  wall, or too dark to make out). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Filters")
	bool bMustBeHidden = true;

	/** Hidden only by walls (stays hidden even if the viewer turns around). Stricter. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Filters")
	bool bHiddenByWallsOnly = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Filters")
	bool bMustBeDark = true;

	/** Max light at the spot (lux, at chest height). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Filters", meta = (ClampMin = "0.0"))
	float MaxIlluminance = 0.25f;

	/** From the spot the creature must see the Center (to watch the player from the dark). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Filters")
	bool bMustSeeCenter = false;

	/** Within this distance of the viewer a creature is noticed even in the dark. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Filters", meta = (ClampMin = "0.0"))
	float NoticeDistanceInDark = 300.0f;

	/** Lux above which a creature in view is noticed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Filters", meta = (ClampMin = "0.0"))
	float NoticeIlluminance = 0.25f;

	/** Spots must be inside this territory (optional). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Filters")
	TObjectPtr<ACreatureTerritoryVolume> Territory = nullptr;

	/** 0 = no path check. Else the querier must reach the spot within this path length (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Filters", meta = (ClampMin = "0.0"))
	float MaxPathLength = 0.0f;

	/** Prefer spots behind the viewer (opposite to where it looks). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weights", meta = (ClampMin = "0.0"))
	float WeightBehind = 0.0f;

	/** Prefer spots in front of the viewer (watching). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weights", meta = (ClampMin = "0.0"))
	float WeightInFront = 0.0f;

	/** Prefer corners and walls close by (doorways, alcoves). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weights", meta = (ClampMin = "0.0"))
	float WeightCover = 1.0f;

	/** Prefer spots close to the querier (quick to reach). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weights", meta = (ClampMin = "0.0"))
	float WeightNearQuerier = 0.5f;

	/** Prefer spots far from the viewer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weights", meta = (ClampMin = "0.0"))
	float WeightFar = 0.0f;

	/** Prefer spots close to the viewer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weights", meta = (ClampMin = "0.0"))
	float WeightNear = 0.0f;

	/** Prefer darker spots. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weights", meta = (ClampMin = "0.0"))
	float WeightDarkness = 0.5f;

	/** Random noise added to scores (0 = always the same best spot). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weights", meta = (ClampMin = "0.0"))
	float RandomWeight = 0.15f;
};

USTRUCT(BlueprintType)
struct CREATUREAI_API FCreatureSpot
{
	GENERATED_BODY()

	/** On the navmesh (feet). */
	UPROPERTY(BlueprintReadOnly, Category = "Spot")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Spot")
	float Score = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Spot")
	float Illuminance = 0.0f;

	/** 0 if not checked. */
	UPROPERTY(BlueprintReadOnly, Category = "Spot")
	float PathLength = 0.0f;
};

/**
 * Finds places for creatures around the player: hidden from the player's eyes, dark, near a
 * corner, behind the player or in front of them, reachable. Samples rings of points around the
 * Center, projects them on the navmesh, filters (cheap tests first) and scores what is left.
 * Cost: up to Rings x PointsPerRing candidates and a handful of traces each; call it every few
 * seconds, not every frame.
 */
UCLASS()
class CREATUREAI_API UCreatureSpotFinder : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Creature|Spots", meta = (WorldContext = "WorldContextObject"))
	static bool FindSpot(const UObject* WorldContextObject, const FCreatureSpotQuery& Query, FCreatureSpot& OutSpot);

	/** Can Viewer make out a creature standing at Location (feet)? View, walls and light. */
	UFUNCTION(BlueprintCallable, Category = "Creature|Spots", meta = (WorldContext = "WorldContextObject"))
	static bool CouldViewerNoticeAt(const UObject* WorldContextObject, AActor* Viewer, FVector Location, AActor* IgnoredActor,
		float NoticeIlluminance = 0.25f, float NoticeDistanceInDark = 300.0f, bool bWallsOnly = false);

	/** 0..1: how enclosed Location is (walls around, at chest height). */
	UFUNCTION(BlueprintCallable, Category = "Creature|Spots", meta = (WorldContext = "WorldContextObject"))
	static float GetCoverScore(const UObject* WorldContextObject, FVector Location, AActor* IgnoredActor, float Radius = 120.0f);
};
