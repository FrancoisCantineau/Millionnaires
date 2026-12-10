#include "CreatureSpotFinder.h"
#include "CreatureTerritoryVolume.h"
#include "FunctionLibrary/VisibilityLibrary.h"
#include "LightSenseLibrary.h"

#include "CollisionQueryParams.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

namespace CreatureSpots
{
	static const TArray<float> BodyHeights = { 40.0f, 100.0f, 160.0f };
	constexpr float ChestHeight = 100.0f;
	constexpr float EyeHeight = 150.0f;
}

float UCreatureSpotFinder::GetCoverScore(const UObject* WorldContextObject, FVector Location, AActor* IgnoredActor, float Radius)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World)
	{
		return 0.0f;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(CreatureCover), false);
	if (IgnoredActor)
	{
		Params.AddIgnoredActor(IgnoredActor);
	}

	const FVector Start = Location + FVector(0.0f, 0.0f, CreatureSpots::ChestHeight);
	bool Hits[8];
	int32 HitCount = 0;
	for (int32 i = 0; i < 8; ++i)
	{
		const float Angle = (PI * 2.0f / 8.0f) * i;
		const FVector End = Start + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f) * Radius;
		Hits[i] = World->LineTraceTestByChannel(Start, End, ECC_Visibility, Params);
		HitCount += Hits[i] ? 1 : 0;
	}

	// A corner: two walls at right angles.
	bool bCorner = false;
	for (int32 i = 0; i < 8 && !bCorner; ++i)
	{
		bCorner = Hits[i] && Hits[(i + 2) % 8];
	}

	return FMath::Clamp(HitCount / 8.0f + (bCorner ? 0.25f : 0.0f), 0.0f, 1.0f);
}

bool UCreatureSpotFinder::CouldViewerNoticeAt(const UObject* WorldContextObject, AActor* Viewer, FVector Location, AActor* IgnoredActor,
	float NoticeIlluminance, float NoticeDistanceInDark, bool bWallsOnly)
{
	if (!Viewer)
	{
		return false;
	}

	if (bWallsOnly)
	{
		// Worst case: the viewer may turn around at any moment, and light can come with them.
		return UVisibilityLibrary::CanWatcherSeeLocation(Viewer, Location, CreatureSpots::BodyHeights, IgnoredActor, /*bRequireInView*/ false);
	}

	if (!UVisibilityLibrary::CanWatcherSeeLocation(Viewer, Location, CreatureSpots::BodyHeights, IgnoredActor, /*bRequireInView*/ true))
	{
		return false;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	float FOV = 90.0f;
	UVisibilityLibrary::GetWatcherViewPoint(Viewer, ViewLocation, ViewRotation, FOV);
	if (FVector::Dist(ViewLocation, Location + FVector(0.0f, 0.0f, CreatureSpots::ChestHeight)) <= NoticeDistanceInDark)
	{
		return true;
	}

	const float Lux = ULightSenseLibrary::GetIlluminanceAt(WorldContextObject, Location + FVector(0.0f, 0.0f, CreatureSpots::ChestHeight), IgnoredActor);
	return Lux >= NoticeIlluminance;
}

bool UCreatureSpotFinder::FindSpot(const UObject* WorldContextObject, const FCreatureSpotQuery& Query, FCreatureSpot& OutSpot)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	UNavigationSystemV1* NavSys = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
	if (!NavSys)
	{
		return false;
	}

	FVector ViewForward = FVector::ForwardVector;
	if (Query.Viewer)
	{
		FVector ViewLocation;
		FRotator ViewRotation;
		float FOV = 90.0f;
		UVisibilityLibrary::GetWatcherViewPoint(Query.Viewer, ViewLocation, ViewRotation, FOV);
		ViewForward = ViewRotation.Vector().GetSafeNormal2D();
		if (ViewForward.IsNearlyZero())
		{
			ViewForward = Query.Viewer->GetActorForwardVector().GetSafeNormal2D();
		}
	}

	const float MinDist = FMath::Min(Query.MinDistance, Query.MaxDistance);
	const float MaxDist = FMath::Max(Query.MaxDistance, MinDist + 1.0f);
	const int32 Rings = FMath::Clamp(Query.Rings, 1, 8);
	const int32 PointsPerRing = FMath::Clamp(Query.PointsPerRing, 4, 32);
	const float MaxLux = FMath::Max(Query.MaxIlluminance, 0.01f);
	const FVector QuerierLocation = Query.Querier ? Query.Querier->GetActorLocation() : Query.Center;

	FCollisionQueryParams LosParams(SCENE_QUERY_STAT(CreatureSpotLos), false);
	if (Query.Querier)
	{
		LosParams.AddIgnoredActor(Query.Querier);
	}
	if (Query.Viewer)
	{
		LosParams.AddIgnoredActor(Query.Viewer);
	}

	TArray<FCreatureSpot> Candidates;
	Candidates.Reserve(Rings * PointsPerRing);

	for (int32 Ring = 0; Ring < Rings; ++Ring)
	{
		const float Radius = FMath::Lerp(MinDist, MaxDist, (Ring + 0.5f) / Rings);
		const float AngleOffset = FMath::FRand() * 2.0f * PI;

		for (int32 Index = 0; Index < PointsPerRing; ++Index)
		{
			const float Angle = AngleOffset + (2.0f * PI * Index) / PointsPerRing;
			const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
			const FVector Sample = Query.Center + Direction * Radius;

			FNavLocation NavLocation;
			if (!NavSys->ProjectPointToNavigation(Sample, NavLocation, FVector(80.0f, 80.0f, 250.0f)))
			{
				continue;
			}
			const FVector Feet = NavLocation.Location;

			if (FMath::Abs(Feet.Z - Query.Center.Z) > 350.0f)
			{
				continue; // another deck
			}
			if (Query.Territory && !Query.Territory->ContainsPoint(Feet))
			{
				continue;
			}

			const float Distance2D = FVector::Dist2D(Feet, Query.Center);
			if (Distance2D < MinDist * 0.8f || Distance2D > MaxDist * 1.1f)
			{
				continue;
			}

			if (Query.bMustBeHidden && Query.Viewer
				&& CouldViewerNoticeAt(WorldContextObject, Query.Viewer, Feet, Query.Querier, Query.NoticeIlluminance, Query.NoticeDistanceInDark, Query.bHiddenByWallsOnly))
			{
				continue;
			}

			const float Lux = ULightSenseLibrary::GetIlluminanceAt(WorldContextObject, Feet + FVector(0.0f, 0.0f, CreatureSpots::ChestHeight), Query.Querier);
			if (Query.bMustBeDark && Lux > MaxLux)
			{
				continue;
			}

			if (Query.bMustSeeCenter
				&& World->LineTraceTestByChannel(Feet + FVector(0.0f, 0.0f, CreatureSpots::EyeHeight), Query.Center, ECC_Visibility, LosParams))
			{
				continue;
			}

			const FVector ToSpot = (Feet - Query.Center).GetSafeNormal2D();
			const float Behind = (1.0f - FVector::DotProduct(ViewForward, ToSpot)) * 0.5f;
			const float Far = FMath::Clamp((Distance2D - MinDist) / (MaxDist - MinDist), 0.0f, 1.0f);

			float Score = Query.WeightBehind * Behind
				+ Query.WeightInFront * (1.0f - Behind)
				+ Query.WeightFar * Far
				+ Query.WeightNear * (1.0f - Far)
				+ Query.WeightDarkness * (1.0f - FMath::Clamp(Lux / MaxLux, 0.0f, 1.0f))
				+ Query.RandomWeight * FMath::FRand();

			if (Query.WeightNearQuerier > 0.0f && Query.Querier)
			{
				Score += Query.WeightNearQuerier * (1.0f - FMath::Clamp(FVector::Dist(QuerierLocation, Feet) / (MaxDist * 2.0f), 0.0f, 1.0f));
			}
			if (Query.WeightCover > 0.0f)
			{
				Score += Query.WeightCover * GetCoverScore(WorldContextObject, Feet, Query.Querier);
			}

			FCreatureSpot& Spot = Candidates.AddDefaulted_GetRef();
			Spot.Location = Feet;
			Spot.Score = Score;
			Spot.Illuminance = Lux;
		}
	}

	if (Candidates.Num() == 0)
	{
		return false;
	}

	Candidates.Sort([](const FCreatureSpot& A, const FCreatureSpot& B) { return A.Score > B.Score; });

	if (Query.MaxPathLength <= 0.0f || !Query.Querier)
	{
		OutSpot = Candidates[0];
		return true;
	}

	const int32 PathChecks = FMath::Min(Candidates.Num(), 5);
	for (int32 i = 0; i < PathChecks; ++i)
	{
		const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World, QuerierLocation, Candidates[i].Location, Query.Querier);
		if (Path && Path->IsValid() && !Path->IsPartial())
		{
			const float Length = Path->GetPathLength();
			if (Length <= Query.MaxPathLength)
			{
				OutSpot = Candidates[i];
				OutSpot.PathLength = Length;
				return true;
			}
		}
	}
	return false;
}
