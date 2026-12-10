// VisibilityLibrary.cpp
#include "FunctionLibrary/VisibilityLibrary.h"

#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
	/** Aspect ratio used when the viewport size is unknown. */
	constexpr float DefaultAspectRatio = 16.0f / 9.0f;

	const APlayerController* FindPlayerController(const AActor* Watcher)
	{
		if (const APlayerController* PC = Cast<APlayerController>(Watcher))
		{
			return PC;
		}
		if (const APawn* Pawn = Cast<APawn>(Watcher))
		{
			return Cast<APlayerController>(Pawn->GetController());
		}
		return nullptr;
	}
}

bool UVisibilityLibrary::CanAnyWatcherSeeActor(const TArray<AActor*>& Watchers, AActor* Target, bool bRequireInView)
{
	for (AActor* Watcher : Watchers)
	{
		if (CanActorSeeActor(Watcher, Target, bRequireInView))
		{
			return true; // one witness is enough
		}
	}
	return false;
}

bool UVisibilityLibrary::CanActorSeeActor(AActor* Watcher, AActor* Target, bool bRequireInView)
{
	if (!Watcher || !Target || !Watcher->GetWorld())
	{
		return false;
	}

	if (bRequireInView)
	{
		return GetActorViewInfo(Watcher, Target).bVisible;
	}

	FVector EyeLocation;
	FRotator EyeRotation;
	float FOV = 90.0f;
	GetWatcherViewPoint(Watcher, EyeLocation, EyeRotation, FOV);

	// Line of sight to the target's centre only (old behaviour).
	return IsSegmentClear(Watcher->GetWorld(), EyeLocation, Target->GetActorLocation(), Watcher, Target);
}

bool UVisibilityLibrary::GetWatcherViewPoint(AActor* Watcher, FVector& OutLocation, FRotator& OutRotation, float& OutFOV)
{
	OutFOV = 90.0f;
	if (!Watcher)
	{
		return false;
	}

	if (const APlayerController* PC = FindPlayerController(Watcher))
	{
		if (const APlayerCameraManager* Camera = PC->PlayerCameraManager)
		{
			OutLocation = Camera->GetCameraLocation();
			OutRotation = Camera->GetCameraRotation();
			OutFOV = Camera->GetFOVAngle();
			return true;
		}
	}

	if (const APawn* Pawn = Cast<APawn>(Watcher))
	{
		Pawn->GetActorEyesViewPoint(OutLocation, OutRotation);
		return true;
	}

	OutLocation = Watcher->GetActorLocation();
	OutRotation = Watcher->GetActorRotation();
	return true;
}

bool UVisibilityLibrary::IsPointInViewFrustum(FVector ViewLocation, FRotator ViewRotation, float HorizontalFOV, FVector Point, float AspectRatio, float MarginDegrees)
{
	const FVector Local = ViewRotation.UnrotateVector(Point - ViewLocation);
	if (Local.X <= KINDA_SMALL_NUMBER)
	{
		return false; // behind the camera
	}

	const float HalfH = FMath::DegreesToRadians(FMath::Clamp(HorizontalFOV * 0.5f + MarginDegrees, 1.0f, 89.0f));
	const float TanH = FMath::Tan(HalfH);
	const float BaseTanV = FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(HorizontalFOV * 0.5f, 1.0f, 89.0f))) / FMath::Max(AspectRatio, 0.1f);
	const float TanV = FMath::Tan(FMath::Clamp(FMath::Atan(BaseTanV) + FMath::DegreesToRadians(MarginDegrees), 0.01f, 1.55f));

	return FMath::Abs(Local.Y) <= Local.X * TanH && FMath::Abs(Local.Z) <= Local.X * TanV;
}

float UVisibilityLibrary::GetViewportAspectRatio(const AActor* Watcher)
{
	if (const APlayerController* PC = FindPlayerController(Watcher))
	{
		int32 SizeX = 0;
		int32 SizeY = 0;
		PC->GetViewportSize(SizeX, SizeY);
		if (SizeX > 0 && SizeY > 0)
		{
			return static_cast<float>(SizeX) / static_cast<float>(SizeY);
		}
	}
	return DefaultAspectRatio;
}

bool UVisibilityLibrary::IsSegmentClear(const UWorld* World, const FVector& From, const FVector& To, const AActor* Watcher, const AActor* Target)
{
	if (!World)
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyAIVisibility), /*bTraceComplex*/ false);
	if (Watcher)
	{
		Params.AddIgnoredActor(Watcher);
		// The player's camera may sit inside the pawn: ignore the pawn when the watcher is its controller.
		if (const APlayerController* PC = Cast<APlayerController>(Watcher))
		{
			if (const APawn* Pawn = PC->GetPawn())
			{
				Params.AddIgnoredActor(Pawn);
			}
		}
	}
	if (Target)
	{
		Params.AddIgnoredActor(Target);
	}

	return !World->LineTraceTestByChannel(From, To, ECC_Visibility, Params);
}

FActorViewInfo UVisibilityLibrary::GetActorViewInfo(AActor* Watcher, AActor* Target, float MaxDistance)
{
	FActorViewInfo Info;
	if (!Watcher || !Target || !Watcher->GetWorld())
	{
		return Info;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	float FOV = 90.0f;
	GetWatcherViewPoint(Watcher, ViewLocation, ViewRotation, FOV);

	FVector Origin;
	FVector Extent;
	Target->GetActorBounds(/*bOnlyCollidingComponents*/ true, Origin, Extent);
	if (Extent.IsNearlyZero())
	{
		Origin = Target->GetActorLocation();
		Extent = FVector(30.0f, 30.0f, 80.0f);
	}

	Info.Distance = FVector::Dist(ViewLocation, Origin);
	const FVector ToTarget = (Origin - ViewLocation).GetSafeNormal();
	Info.AngleFromViewCenter = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(ViewRotation.Vector(), ToTarget), -1.0f, 1.0f)));

	if (MaxDistance > 0.0f && Info.Distance > MaxDistance)
	{
		return Info;
	}

	// Centre, head, lower body and both sides as seen from the camera.
	const FVector Right = FVector::CrossProduct(FVector::UpVector, ToTarget).GetSafeNormal();
	const float Side = FMath::Min(Extent.X, Extent.Y) * 0.7f;
	const FVector Points[] = {
		Origin,
		Origin + FVector(0.0f, 0.0f, Extent.Z * 0.85f),
		Origin - FVector(0.0f, 0.0f, Extent.Z * 0.6f),
		Origin + Right * Side,
		Origin - Right * Side
	};

	const float Aspect = GetViewportAspectRatio(Watcher);
	const UWorld* World = Watcher->GetWorld();
	int32 VisibleCount = 0;
	for (const FVector& Point : Points)
	{
		if (!IsPointInViewFrustum(ViewLocation, ViewRotation, FOV, Point, Aspect))
		{
			continue;
		}
		Info.bInView = true;
		if (IsSegmentClear(World, ViewLocation, Point, Watcher, Target))
		{
			++VisibleCount;
		}
	}

	Info.bVisible = VisibleCount > 0;
	Info.VisibleFraction = static_cast<float>(VisibleCount) / UE_ARRAY_COUNT(Points);
	return Info;
}

bool UVisibilityLibrary::CanWatcherSeeLocation(AActor* Watcher, FVector Location, const TArray<float>& HeightOffsets, AActor* IgnoredActor, bool bRequireInView)
{
	if (!Watcher || !Watcher->GetWorld())
	{
		return false;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	float FOV = 90.0f;
	GetWatcherViewPoint(Watcher, ViewLocation, ViewRotation, FOV);
	const float Aspect = GetViewportAspectRatio(Watcher);

	static const TArray<float> DefaultHeights = { 40.0f, 100.0f, 160.0f };
	const TArray<float>& Heights = HeightOffsets.Num() > 0 ? HeightOffsets : DefaultHeights;

	for (const float Height : Heights)
	{
		const FVector Point = Location + FVector(0.0f, 0.0f, Height);
		if (bRequireInView && !IsPointInViewFrustum(ViewLocation, ViewRotation, FOV, Point, Aspect, 5.0f))
		{
			continue;
		}
		if (IsSegmentClear(Watcher->GetWorld(), ViewLocation, Point, Watcher, IgnoredActor))
		{
			return true;
		}
	}
	return false;
}
