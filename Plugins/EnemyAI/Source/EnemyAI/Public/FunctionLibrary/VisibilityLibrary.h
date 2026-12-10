// VisibilityLibrary.h
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "VisibilityLibrary.generated.h"

/** What a watcher (usually the player's camera) sees of a target. */
USTRUCT(BlueprintType)
struct ENEMYAI_API FActorViewInfo
{
	GENERATED_BODY()

	/** At least one sample point of the target is inside the watcher's view frustum. */
	UPROPERTY(BlueprintReadOnly, Category = "Visibility")
	bool bInView = false;

	/** At least one sample point inside the view is not blocked by the world. */
	UPROPERTY(BlueprintReadOnly, Category = "Visibility")
	bool bVisible = false;

	/** Share of the target's sample points that are both in view and unblocked (0..1). */
	UPROPERTY(BlueprintReadOnly, Category = "Visibility")
	float VisibleFraction = 0.0f;

	/** Angle between the view direction and the target centre, in degrees. */
	UPROPERTY(BlueprintReadOnly, Category = "Visibility")
	float AngleFromViewCenter = 180.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Visibility")
	float Distance = 0.0f;
};

/**
 * "Can they see it?" helpers shared by AI code.
 * The watcher's view is the player's camera when the watcher is (or is controlled by) a player,
 * otherwise the pawn's eyes. The view frustum uses the camera FOV and an aspect ratio.
 */
UCLASS()
class ENEMYAI_API UVisibilityLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** True if ANY of Watchers currently has an unobstructed line of sight to Target — one
	 *  witness is enough to count as "seen". Solo callers pass a single-element array, a
	 *  multiplayer caller passes every player's pawn.
	 *  bRequireInView: the target must also be inside the watcher's view frustum, so a player who
	 *  looks away no longer "sees" it (false = line of sight only, the old behaviour). */
	UFUNCTION(BlueprintCallable, Category = "Visibility")
	static bool CanAnyWatcherSeeActor(const TArray<AActor*>& Watchers, AActor* Target, bool bRequireInView = false);

	/** Detailed view of Target by Watcher (frustum, line of sight on several points of its bounds). */
	UFUNCTION(BlueprintCallable, Category = "Visibility")
	static FActorViewInfo GetActorViewInfo(AActor* Watcher, AActor* Target, float MaxDistance = 0.0f);

	/** True if Watcher could see a body standing at Location: any of HeightOffsets (above Location)
	 *  is in view and unblocked. IgnoredActor never blocks (e.g. the creature itself). */
	UFUNCTION(BlueprintCallable, Category = "Visibility")
	static bool CanWatcherSeeLocation(AActor* Watcher, FVector Location, const TArray<float>& HeightOffsets, AActor* IgnoredActor = nullptr, bool bRequireInView = true);

	/** The watcher's view point: player camera if any, else pawn eyes, else actor location.
	 *  OutFOV is the horizontal field of view in degrees. */
	UFUNCTION(BlueprintCallable, Category = "Visibility")
	static bool GetWatcherViewPoint(AActor* Watcher, FVector& OutLocation, FRotator& OutRotation, float& OutFOV);

	/** True if Point is inside the frustum (horizontal FOV, aspect width/height), with an extra
	 *  angular margin in degrees (positive = a bit wider than the screen). */
	UFUNCTION(BlueprintPure, Category = "Visibility")
	static bool IsPointInViewFrustum(FVector ViewLocation, FRotator ViewRotation, float HorizontalFOV, FVector Point, float AspectRatio = 1.7778f, float MarginDegrees = 0.0f);

private:
	static bool CanActorSeeActor(AActor* Watcher, AActor* Target, bool bRequireInView);
	static bool IsSegmentClear(const UWorld* World, const FVector& From, const FVector& To, const AActor* Watcher, const AActor* Target);
	static float GetViewportAspectRatio(const AActor* Watcher);
};
