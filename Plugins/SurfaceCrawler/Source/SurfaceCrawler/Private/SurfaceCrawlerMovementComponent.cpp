#include "SurfaceCrawlerMovementComponent.h"

#include "SurfaceCrawlerModule.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

namespace SurfaceCrawler
{
	/** Angle between two unit vectors, in degrees. */
	static float AngleBetween(const FVector& A, const FVector& B)
	{
		return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A, B), -1.0f, 1.0f)));
	}

	/** Any unit vector perpendicular to Up. */
	static FVector AnyPerpendicular(const FVector& Up)
	{
		const FVector Ref = FMath::Abs(Up.Z) < 0.9f ? FVector::UpVector : FVector::ForwardVector;
		return FVector::CrossProduct(Ref, Up).GetSafeNormal();
	}
}

USurfaceCrawlerMovementComponent::USurfaceCrawlerMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	bUpdateOnlyIfRendered = false;
	bAutoActivate = true;
}

void USurfaceCrawlerMovementComponent::SetUpdatedComponent(USceneComponent* NewUpdatedComponent)
{
	Super::SetUpdatedComponent(NewUpdatedComponent);
	if (UpdatedComponent)
	{
		const FQuat Rotation = UpdatedComponent->GetComponentQuat();
		SurfaceUp = Rotation.GetUpVector();
		SmoothedUp = SurfaceUp;
		Heading = FVector::VectorPlaneProject(Rotation.GetForwardVector(), SurfaceUp).GetSafeNormal();
		if (Heading.IsNearlyZero())
		{
			Heading = SurfaceCrawler::AnyPerpendicular(SurfaceUp);
		}
	}
}

float USurfaceCrawlerMovementComponent::GetCrawlerRadius() const
{
	if (const USphereComponent* Sphere = Cast<USphereComponent>(UpdatedComponent))
	{
		return Sphere->GetScaledSphereRadius();
	}
	return CollisionRadius;
}

FVector USurfaceCrawlerMovementComponent::GetHeadingRight() const
{
	// Unreal frame: Z (up) x X (forward) = Y (right).
	return FVector::CrossProduct(SurfaceUp, Heading).GetSafeNormal();
}

void USurfaceCrawlerMovementComponent::TurnHeading(float Degrees)
{
	if (!FMath::IsNearlyZero(Degrees))
	{
		Heading = FQuat(SurfaceUp, FMath::DegreesToRadians(Degrees)).RotateVector(Heading).GetSafeNormal();
	}
}

void USurfaceCrawlerMovementComponent::SetHeading(FVector Direction)
{
	const FVector Projected = FVector::VectorPlaneProject(Direction, SurfaceUp).GetSafeNormal();
	if (!Projected.IsNearlyZero())
	{
		Heading = Projected;
	}
}

void USurfaceCrawlerMovementComponent::Hop(float PushSpeed, float ForwardSpeed)
{
	if (!bOnSurface)
	{
		return;
	}
	Velocity += SurfaceUp * PushSpeed + Heading * ForwardSpeed;
	RegripDelay = 0.2f;
	LetGo();
}

void USurfaceCrawlerMovementComponent::LetGo()
{
	if (bOnSurface)
	{
		bOnSurface = false;
		OnLetGo.Broadcast();
	}
}

FCollisionQueryParams USurfaceCrawlerMovementComponent::MakeQueryParams() const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SurfaceCrawler), false, GetOwner());
	return Params;
}

bool USurfaceCrawlerMovementComponent::IsWalkableNormal(const FVector& Normal) const
{
	return Normal.Z >= FMath::Cos(FMath::DegreesToRadians(MaxWalkableSlope));
}

bool USurfaceCrawlerMovementComponent::CanGrip(const FHitResult& Hit) const
{
	if (!Hit.bBlockingHit || Hit.bStartPenetrating)
	{
		return false;
	}
	const AActor* Actor = Hit.GetActor();
	if (Actor && (Actor->IsA<APawn>() || (!NoGripTag.IsNone() && Actor->ActorHasTag(NoGripTag))))
	{
		return false;
	}
	if (const UPrimitiveComponent* Component = Hit.GetComponent())
	{
		if (!NoGripTag.IsNone() && Component->ComponentHasTag(NoGripTag))
		{
			return false;
		}
	}
	return bCanClimb || IsWalkableNormal(Hit.ImpactNormal);
}

void USurfaceCrawlerMovementComponent::ReorientTo(const FVector& NewUp, bool bBroadcast)
{
	const FVector Up = NewUp.GetSafeNormal();
	if (Up.IsNearlyZero())
	{
		return;
	}
	// Parallel transport: the rotation that brings the old normal onto the new one also carries
	// the heading and the velocity over the corner (forward on the floor becomes up the wall).
	const FQuat Delta = FQuat::FindBetweenNormals(SurfaceUp, Up);
	Heading = FVector::VectorPlaneProject(Delta.RotateVector(Heading), Up).GetSafeNormal();
	if (Heading.IsNearlyZero())
	{
		Heading = SurfaceCrawler::AnyPerpendicular(Up);
	}
	Velocity = Delta.RotateVector(Velocity);
	const bool bBigChange = SurfaceCrawler::AngleBetween(SurfaceUp, Up) > ClimbAngle;
	SurfaceUp = Up;
	if (bBroadcast && bBigChange)
	{
		OnSurfaceChanged.Broadcast(SurfaceUp);
	}
}

void USurfaceCrawlerMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!PawnOwner || !UpdatedComponent || ShouldSkipUpdate(DeltaTime) || DeltaTime <= 0.0f)
	{
		return;
	}

	const FVector Input = ConsumeInputVector().GetClampedToMaxSize(1.0f);
	RegripDelay = FMath::Max(0.0f, RegripDelay - DeltaTime);

	if (bOnSurface)
	{
		TickOnSurface(DeltaTime, Input);
	}
	else
	{
		TickFalling(DeltaTime, Input);
	}

	UpdateRotation(DeltaTime);
	UpdateComponentVelocity();
}

void USurfaceCrawlerMovementComponent::TickOnSurface(float DeltaTime, const FVector& Input)
{
	// Wanted velocity on the surface plane, keeping the input's strength (analog sticks).
	FVector Wanted = FVector::VectorPlaneProject(Input, SurfaceUp);
	if (!Wanted.IsNearlyZero())
	{
		Wanted = Wanted.GetSafeNormal() * Input.Size() * GetMaxSpeed();
	}
	FVector Tangent = FVector::VectorPlaneProject(Velocity, SurfaceUp);
	Tangent = FMath::VInterpConstantTo(Tangent, Wanted, DeltaTime, Wanted.IsNearlyZero() ? BrakingDeceleration : Acceleration);
	Velocity = Tangent;

	const FVector MoveDirection = Velocity.GetSafeNormal();
	const FVector Delta = Velocity * DeltaTime;
	if (!Delta.IsNearlyZero())
	{
		FHitResult Hit;
		SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), true, Hit);
		if (Hit.IsValidBlockingHit())
		{
			const float Angle = SurfaceCrawler::AngleBetween(Hit.ImpactNormal, SurfaceUp);
			if (Angle > ClimbAngle && bCanClimb && CanGrip(Hit))
			{
				// Concave corner: the wall ahead becomes the floor.
				ReorientTo(Hit.ImpactNormal, true);
				const float Remaining = (1.0f - Hit.Time);
				FHitResult Second;
				SafeMoveUpdatedComponent(Velocity * DeltaTime * Remaining, UpdatedComponent->GetComponentQuat(), true, Second);
			}
			else if (!bCanClimb && Angle > 1.0f && CanGrip(Hit))
			{
				// Slope it can drive up.
				ReorientTo(Hit.ImpactNormal, false);
				SlideAlongSurface(Delta, 1.0f - Hit.Time, Hit.Normal, Hit, true);
			}
			else
			{
				SlideAlongSurface(Delta, 1.0f - Hit.Time, Hit.Normal, Hit, true);
			}
		}
	}

	if (!StickToSurface(MoveDirection.IsNearlyZero() ? Heading : MoveDirection))
	{
		LetGo();
	}
}

bool USurfaceCrawlerMovementComponent::StickToSurface(const FVector& MoveDirection)
{
	UWorld* World = GetWorld();
	UPrimitiveComponent* Primitive = UpdatedPrimitive;
	if (!World || !Primitive)
	{
		return false;
	}

	const float Radius = GetCrawlerRadius();
	const ECollisionChannel Channel = Primitive->GetCollisionObjectType();
	FCollisionQueryParams Params = MakeQueryParams();
	FCollisionResponseParams Response;
	Primitive->InitSweepCollisionParams(Params, Response);

	const FVector Location = UpdatedComponent->GetComponentLocation();
	const FVector Down = -SurfaceUp;

	// 1. Surface still under us: follow its normal (a sphere rolling over an edge sees the normal
	//    turn little by little, which makes convex corners smooth) and keep the hover gap.
	FHitResult Hit;
	const FCollisionShape Probe = FCollisionShape::MakeSphere(Radius * 0.9f);
	const FVector ProbeEnd = Location + Down * (Radius * 0.1f + HoverHeight + ProbeDistance);
	if (World->SweepSingleByChannel(Hit, Location, ProbeEnd, FQuat::Identity, Channel, Probe, Params, Response) && CanGrip(Hit))
	{
		const FVector HitUp = Hit.Normal.GetSafeNormal();
		if (SurfaceCrawler::AngleBetween(HitUp, SurfaceUp) < 75.0f)
		{
			ReorientTo(HitUp, true);
		}
		const float Gap = Hit.Distance - Radius * 0.1f;
		if (Gap > HoverHeight)
		{
			FHitResult Snap;
			SafeMoveUpdatedComponent(Down * (Gap - HoverHeight), UpdatedComponent->GetComponentQuat(), true, Snap);
		}
		return true;
	}

	if (!bCanClimb)
	{
		return false; // carts drive off ledges
	}

	// 2. Nothing under us: we walked past an edge. Look back under the edge for the face around it.
	const FVector Dir = FVector::VectorPlaneProject(MoveDirection, SurfaceUp).GetSafeNormal();
	if (Dir.IsNearlyZero())
	{
		return false;
	}
	const FVector Below = Location + Down * (Radius + ProbeDistance);
	const FVector Back = Below - Dir * (Radius * 2.0f + ProbeDistance);
	FHitResult Wrap;
	const FCollisionShape Small = FCollisionShape::MakeSphere(Radius * 0.5f);
	if (!World->SweepSingleByChannel(Wrap, Below, Back, FQuat::Identity, Channel, Small, Params, Response) || !CanGrip(Wrap))
	{
		return false;
	}

	const FVector NewUp = Wrap.ImpactNormal.GetSafeNormal();
	const FVector NewLocation = Wrap.ImpactPoint + NewUp * (Radius + HoverHeight);
	if (World->OverlapBlockingTestByChannel(NewLocation, FQuat::Identity, Channel, FCollisionShape::MakeSphere(Radius), Params, Response))
	{
		return false;
	}
	ReorientTo(NewUp, true);
	UpdatedComponent->SetWorldLocation(NewLocation, false, nullptr, ETeleportType::TeleportPhysics);
	return true;
}

void USurfaceCrawlerMovementComponent::TickFalling(float DeltaTime, const FVector& Input)
{
	// World gravity of the current physics volume: zero-gravity volumes make the crawler float.
	Velocity.Z += GetGravityZ() * DeltaTime;
	if (!Input.IsNearlyZero())
	{
		Velocity += Input * Acceleration * AirControl * DeltaTime;
	}

	const FVector Delta = Velocity * DeltaTime;
	if (Delta.IsNearlyZero())
	{
		return;
	}

	FHitResult Hit;
	SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), true, Hit);
	if (!Hit.IsValidBlockingHit())
	{
		return;
	}

	if (RegripDelay <= 0.0f && CanGrip(Hit))
	{
		// Grip: the surface becomes the floor. Heading is projected (not transported: we jumped).
		SurfaceUp = Hit.ImpactNormal.GetSafeNormal();
		Heading = FVector::VectorPlaneProject(Heading, SurfaceUp).GetSafeNormal();
		if (Heading.IsNearlyZero())
		{
			Heading = SurfaceCrawler::AnyPerpendicular(SurfaceUp);
		}
		Velocity = FVector::VectorPlaneProject(Velocity, SurfaceUp) * 0.3f;
		bOnSurface = true;
		OnLanded.Broadcast(SurfaceUp);
		return;
	}

	SlideAlongSurface(Delta, 1.0f - Hit.Time, Hit.Normal, Hit, true);
	Velocity = FVector::VectorPlaneProject(Velocity, Hit.Normal);
}

void USurfaceCrawlerMovementComponent::UpdateRotation(float DeltaTime)
{
	const float Alpha = 1.0f - FMath::Exp(-UpSmoothingSpeed * DeltaTime);
	const FQuat Towards = FQuat::FindBetweenNormals(SmoothedUp, SurfaceUp);
	SmoothedUp = FQuat::Slerp(FQuat::Identity, Towards, Alpha).RotateVector(SmoothedUp).GetSafeNormal();

	const FQuat Rotation = FRotationMatrix::MakeFromZX(SmoothedUp, Heading).ToQuat();
	FHitResult Unused;
	MoveUpdatedComponent(FVector::ZeroVector, Rotation, false, &Unused);
}
