#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PawnMovementComponent.h"
#include "SurfaceCrawlerMovementComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCrawlerSurfaceChanged, FVector, NewSurfaceUp);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCrawlerLanded, FVector, SurfaceUp);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCrawlerLetGo);

/**
 * Movement for a small pawn that crawls on surfaces. The pawn's root must be a sphere (its radius
 * is the crawler's size; another root works with CollisionRadius).
 *
 * - bCanClimb (spider): grips any surface. Walking into a wall climbs it (concave corner), walking
 *   over an edge wraps around it (convex corner), ceilings work the same. Gravity does not apply
 *   while gripping; Hop() lets go, then the pawn falls (world gravity, so zero-gravity physics
 *   volumes make it float) until it touches a surface it can grip.
 * - !bCanClimb (cart): stays on surfaces flatter than MaxWalkableSlope, falls off ledges.
 *
 * The crawler keeps a Heading (forward on the surface), carried over every corner so "forward"
 * stays forward when the floor becomes a wall. Input (AddMovementInput) is in world space and is
 * projected on the surface: use GetHeading() / GetHeadingRight() to build it. TurnHeading turns
 * on the surface. The root's rotation follows the surface (smoothed) and the heading.
 *
 * Surfaces whose actor or component carries NoGripTag are never gripped (glass, hot pipes);
 * pawns are never climbed.
 */
UCLASS(ClassGroup = Movement, meta = (BlueprintSpawnableComponent))
class SURFACECRAWLER_API USurfaceCrawlerMovementComponent : public UPawnMovementComponent
{
	GENERATED_BODY()

public:
	USurfaceCrawlerMovementComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void SetUpdatedComponent(USceneComponent* NewUpdatedComponent) override;
	virtual float GetMaxSpeed() const override { return MaxSpeed * SpeedMultiplier; }
	virtual bool IsMovingOnGround() const override { return bOnSurface; }
	virtual bool IsFalling() const override { return !bOnSurface; }

	/** Crawl speed on a surface (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface Crawler", meta = (ClampMin = "0"))
	float MaxSpeed = 220.0f;

	/** Multiplies MaxSpeed (low battery, damaged, carrying something). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface Crawler", meta = (ClampMin = "0"))
	float SpeedMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface Crawler", meta = (ClampMin = "0"))
	float Acceleration = 1400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface Crawler", meta = (ClampMin = "0"))
	float BrakingDeceleration = 1800.0f;

	/** Grip walls and ceilings (spider). Off: ground only (cart). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface Crawler")
	bool bCanClimb = true;

	/** Without bCanClimb: steepest slope it can drive on (degrees from world up). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface Crawler", meta = (ClampMin = "0", ClampMax = "89", EditCondition = "!bCanClimb"))
	float MaxWalkableSlope = 35.0f;

	/** Hitting a surface tilted more than this (degrees from the current one) climbs onto it. Below, it is a bump taken by sliding. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface Crawler", meta = (ClampMin = "5", ClampMax = "89"))
	float ClimbAngle = 35.0f;

	/** Gap kept between the collision sphere and the surface (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface Crawler", meta = (ClampMin = "0"))
	float HoverHeight = 1.0f;

	/** How far it looks for the surface under it before deciding it walked over an edge (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface Crawler", meta = (ClampMin = "1"))
	float ProbeDistance = 18.0f;

	/** Steering while falling, as a fraction of Acceleration. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface Crawler", meta = (ClampMin = "0", ClampMax = "1"))
	float AirControl = 0.15f;

	/** How fast the body turns to a new surface (higher = snappier). Collision does not wait for it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface Crawler", meta = (ClampMin = "0.1"))
	float UpSmoothingSpeed = 10.0f;

	/** Size when the root is not a sphere (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface Crawler", meta = (ClampMin = "1"))
	float CollisionRadius = 12.0f;

	/** Actors or components with this tag are never gripped. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface Crawler")
	FName NoGripTag = TEXT("NoGrip");

	/** Turns the heading around the surface normal (degrees, positive = right). */
	UFUNCTION(BlueprintCallable, Category = "Surface Crawler")
	void TurnHeading(float Degrees);

	/** Points the heading along Direction (projected on the surface). */
	UFUNCTION(BlueprintCallable, Category = "Surface Crawler")
	void SetHeading(FVector Direction);

	/** Lets go of the surface with a push along its normal (cm/s). The crawler then falls until it grips something. */
	UFUNCTION(BlueprintCallable, Category = "Surface Crawler")
	void Hop(float PushSpeed = 250.0f, float ForwardSpeed = 120.0f);

	/** Normal of the surface it grips (or last gripped). */
	UFUNCTION(BlueprintPure, Category = "Surface Crawler")
	FVector GetSurfaceUp() const { return SurfaceUp; }

	/** SurfaceUp smoothed over time: use it for visuals and cameras. */
	UFUNCTION(BlueprintPure, Category = "Surface Crawler")
	FVector GetSmoothedUp() const { return SmoothedUp; }

	/** Forward on the surface (unit, perpendicular to SurfaceUp). */
	UFUNCTION(BlueprintPure, Category = "Surface Crawler")
	FVector GetHeading() const { return Heading; }

	/** Right on the surface. */
	UFUNCTION(BlueprintPure, Category = "Surface Crawler")
	FVector GetHeadingRight() const;

	UFUNCTION(BlueprintPure, Category = "Surface Crawler")
	bool IsOnSurface() const { return bOnSurface; }

	/** Radius used for collision and probes. */
	UFUNCTION(BlueprintPure, Category = "Surface Crawler")
	float GetCrawlerRadius() const;

	/** The surface changed by more than a bump (corner, wall, ceiling). */
	UPROPERTY(BlueprintAssignable, Category = "Surface Crawler")
	FOnCrawlerSurfaceChanged OnSurfaceChanged;

	/** Gripped a surface after falling. */
	UPROPERTY(BlueprintAssignable, Category = "Surface Crawler")
	FOnCrawlerLanded OnLanded;

	/** Lost the surface (hop, edge it cannot wrap, ledge). */
	UPROPERTY(BlueprintAssignable, Category = "Surface Crawler")
	FOnCrawlerLetGo OnLetGo;

private:
	void TickOnSurface(float DeltaTime, const FVector& Input);
	void TickFalling(float DeltaTime, const FVector& Input);

	/** Keeps the crawler on the surface after a move. False if there is nothing left to grip. */
	bool StickToSurface(const FVector& MoveDirection);

	/** Turns the surface frame to NewUp, carrying heading and velocity over the corner. */
	void ReorientTo(const FVector& NewUp, bool bBroadcast);

	bool CanGrip(const FHitResult& Hit) const;
	bool IsWalkableNormal(const FVector& Normal) const;
	void LetGo();
	void UpdateRotation(float DeltaTime);
	FCollisionQueryParams MakeQueryParams() const;

	FVector SurfaceUp = FVector::UpVector;
	FVector SmoothedUp = FVector::UpVector;
	FVector Heading = FVector::ForwardVector;
	bool bOnSurface = false;

	/** After a hop, surfaces are not gripped again for a moment (s). */
	float RegripDelay = 0.0f;
};
