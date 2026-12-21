#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TraversalLadderVolume.generated.h"

class UArrowComponent;
class UBoxComponent;
class UPrimitiveComponent;
class USoundBase;
struct FHitResult;

/**
 * A free first-person ladder: put this box on any ladder mesh (from a pack, a pipe rack, rungs
 * welded on a wall). No animation, no context, no interaction prompt: walk into it facing the rungs
 * and you climb.
 *
 * Layout: the rungs are on the BACK face of the box (local -X); the climber stands on the front
 * side, where the arrow points. Scale the box so it covers the ladder from the floor to a little
 * above the top floor (the top exit climbs onto it).
 *
 * Controls on the ladder (Traversal Moves component): forward / back = up / down (looking down while
 * facing the rungs, or facing away from them, reverses forward), strafe = along wide ladders,
 * crouch held = slide down, jump = push off backwards. At the top you climb onto the floor; at the
 * bottom you step off. From an upper floor, walk into the box facing the hole to grab it.
 */
UCLASS(meta = (DisplayName = "Traversal Ladder Volume"))
class TRAVERSALMOVES_API ATraversalLadderVolume : public AActor
{
	GENERATED_BODY()

public:
	ATraversalLadderVolume();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ladder")
	TObjectPtr<UArrowComponent> ClimbSide;

	/** Broken, blocked, or not reachable yet: walking into it does nothing (a climber falls off). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder")
	bool bEnabled = true;

	/** At the top, climb onto the floor behind the ladder. Off for a ladder ending under a hatch. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder")
	bool bTopExit = true;

	/** Crouch held slides down fast (hands on the rails). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder")
	bool bAllowSlideDown = true;

	/** Climb speed multiplier (rusty, wet, narrow ladder < 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder", meta = (ClampMin = "0.1"))
	float ClimbSpeedMultiplier = 1.0f;

	/** Distance between rungs (cm): one rung sound and one noise each time. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder", meta = (ClampMin = "5.0"))
	float RungSpacing = 30.0f;

	/** Noise multiplier heard by creatures (metal ladder 1, rope 0.3). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder", meta = (ClampMin = "0.0"))
	float NoiseMultiplier = 1.0f;

	/** One picked at random per rung. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder|Sound")
	TArray<TObjectPtr<USoundBase>> RungSounds;

	/** The ladder's own meshes: the climber passes through them while on it and while climbing off the
	 *  top (rails sticking up above the landing would block the capsule otherwise). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder")
	TArray<TObjectPtr<AActor>> PassThroughActors;

	/** Name sent with Event.Traversal.Started / Finished (Ladder by default; a tutorial can tell ladders apart). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ladder")
	FName EventName = TEXT("Ladder");

	UFUNCTION(BlueprintCallable, Category = "Ladder")
	void SetLadderEnabled(bool bInEnabled) { bEnabled = bInEnabled; }

	/** Horizontal direction from the rungs toward the climber. */
	FVector GetClimbSideDirection() const;

	/** A point on the plane of the rungs. */
	FVector GetRungPlanePoint() const;

	/** Unit vector along the rungs (local Y). */
	FVector GetLateralDirection() const;

	float GetBottomZ() const;
	float GetTopZ() const;

	/** Half the usable width (cm). */
	float GetHalfWidth() const;

	/** Lateral offset of Location from the ladder's centre line (cm). */
	float GetLateralOffset(const FVector& Location) const;

	/** True if Location is inside the box grown by Margin (cm). */
	bool IsInside(const FVector& Location, float Margin = 0.0f) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
};
