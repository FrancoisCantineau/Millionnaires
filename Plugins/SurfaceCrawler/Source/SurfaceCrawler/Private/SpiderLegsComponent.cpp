#include "SpiderLegsComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "UObject/ConstructorHelpers.h"

USpiderLegsComponent::USpiderLegsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// After the movement of the frame, so feet follow the body where it really is.
	PrimaryComponentTick.TickGroup = TG_PostPhysics;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Cylinder.Succeeded())
	{
		SegmentMesh = Cylinder.Object;
	}
}

void USpiderLegsComponent::BeginPlay()
{
	Super::BeginPlay();
	BuildLegs();
}

void USpiderLegsComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (UStaticMeshComponent* Segment : SegmentComponents)
	{
		if (IsValid(Segment))
		{
			Segment->DestroyComponent();
		}
	}
	SegmentComponents.Reset();
	Legs.Reset();
	Super::EndPlay(EndPlayReason);
}

void USpiderLegsComponent::BuildLegs()
{
	AActor* Owner = GetOwner();
	if (!Owner || !SegmentMesh)
	{
		return;
	}

	auto MakeSegment = [this, Owner]()
	{
		UStaticMeshComponent* Segment = NewObject<UStaticMeshComponent>(Owner);
		Segment->SetStaticMesh(SegmentMesh);
		if (SegmentMaterial)
		{
			Segment->SetMaterial(0, SegmentMaterial);
		}
		Segment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Segment->SetGenerateOverlapEvents(false);
		Segment->SetCanEverAffectNavigation(false);
		Segment->SetUsingAbsoluteLocation(true);
		Segment->SetUsingAbsoluteRotation(true);
		Segment->SetUsingAbsoluteScale(true);
		Segment->SetupAttachment(this);
		Segment->RegisterComponent();
		SegmentComponents.Add(Segment);
		return Segment;
	};

	Legs.Reset();
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const float Sign = Side == 0 ? -1.0f : 1.0f; // left, right
		for (int32 Index = 0; Index < LegsPerSide; ++Index)
		{
			const float T = LegsPerSide > 1 ? float(Index) / float(LegsPerSide - 1) : 0.5f;
			const float Yaw = FMath::DegreesToRadians(Sign * (90.0f - LegSpread * 0.5f + LegSpread * T));
			const FVector Dir(FMath::Cos(Yaw), FMath::Sin(Yaw), 0.0f);

			FLeg& Leg = Legs.AddDefaulted_GetRef();
			Leg.HipLocal = Dir * HipRadius;
			Leg.RestLocal = Dir * FootReach;
			Leg.Upper = MakeSegment();
			Leg.Lower = MakeSegment();
		}
	}
}

FVector USpiderLegsComponent::FindFootTarget(const FTransform& Body, const FLeg& Leg) const
{
	const FVector Up = Body.GetUnitAxis(EAxis::Z);
	const FVector Rest = Body.TransformPositionNoScale(Leg.RestLocal);
	const FVector Start = Rest + Up * 8.0f;
	const FVector End = Rest - Up * TraceDepth;

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SpiderLegs), false, GetOwner());
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		return Hit.ImpactPoint;
	}
	// Nothing to stand on (falling): legs hang a little below the body.
	return Rest - Up * (TraceDepth * 0.4f);
}

bool USpiderLegsComponent::CanStep(int32 Index) const
{
	const int32 PerSide = FMath::Max(1, LegsPerSide);
	const int32 Side = Index / PerSide;
	const int32 Row = Index % PerSide;

	auto IsStepping = [this](int32 Other)
	{
		return Legs.IsValidIndex(Other) && Legs[Other].StepAlpha >= 0.0f;
	};

	// Neighbours on the same side, and the leg opposite.
	if (Row > 0 && IsStepping(Index - 1))
	{
		return false;
	}
	if (Row < PerSide - 1 && IsStepping(Index + 1))
	{
		return false;
	}
	return !IsStepping((1 - Side) * PerSide + Row);
}

void USpiderLegsComponent::PlaceSegment(UStaticMeshComponent* Segment, const FVector& From, const FVector& To) const
{
	if (!Segment)
	{
		return;
	}
	const FVector Delta = To - From;
	const float Length = Delta.Size();
	if (Length < KINDA_SMALL_NUMBER)
	{
		return;
	}
	const FRotator Rotation = FRotationMatrix::MakeFromZ(Delta / Length).Rotator();
	const float Width = Thickness / SegmentMeshWidth;
	Segment->SetWorldLocationAndRotation((From + To) * 0.5f, Rotation);
	Segment->SetWorldScale3D(FVector(Width, Width, Length / SegmentMeshHeight));
}

void USpiderLegsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!GetWorld() || Legs.Num() == 0)
	{
		return;
	}

	const FTransform Body = GetComponentTransform();
	const FVector Up = Body.GetUnitAxis(EAxis::Z);
	const FVector Centre = Body.GetLocation();

	for (int32 Index = 0; Index < Legs.Num(); ++Index)
	{
		FLeg& Leg = Legs[Index];
		const FVector Target = FindFootTarget(Body, Leg);
		if (!Leg.bInitialised)
		{
			Leg.Foot = Target;
			Leg.bInitialised = true;
		}

		if (!bLegsFrozen)
		{
			if (Leg.StepAlpha >= 0.0f)
			{
				Leg.StepAlpha += DeltaTime / StepDuration;
				if (Leg.StepAlpha >= 1.0f)
				{
					Leg.Foot = Leg.StepTo;
					Leg.StepAlpha = -1.0f;
					OnFootDown.Broadcast(Leg.Foot);
				}
				else
				{
					const float A = FMath::SmoothStep(0.0f, 1.0f, Leg.StepAlpha);
					Leg.Foot = FMath::Lerp(Leg.StepFrom, Leg.StepTo, A) + Up * StepHeight * FMath::Sin(PI * Leg.StepAlpha);
				}
			}
			else
			{
				const float Distance = FVector::Dist(Leg.Foot, Target);
				if (Distance > StepThreshold * 3.0f)
				{
					Leg.Foot = Target; // teleport, fall, sharp corner: no point animating
				}
				else if (Distance > StepThreshold && CanStep(Index))
				{
					Leg.StepFrom = Leg.Foot;
					Leg.StepTo = Target + (Target - Leg.Foot).GetSafeNormal() * StepThreshold * 0.3f;
					Leg.StepAlpha = 0.0f;
				}
			}
		}

		// Two-bone IK: knee up and outwards.
		const FVector Hip = Body.TransformPositionNoScale(Leg.HipLocal);
		const FVector ToFoot = Leg.Foot - Hip;
		const float A = UpperLength;
		const float B = LowerLength;
		const float Reach = FMath::Clamp(ToFoot.Size(), FMath::Abs(A - B) + 0.01f, A + B - 0.01f);
		const FVector Dir = ToFoot.GetSafeNormal(KINDA_SMALL_NUMBER, Up * -1.0f);
		const float Along = (A * A - B * B + Reach * Reach) / (2.0f * Reach);
		const float Height = FMath::Sqrt(FMath::Max(A * A - Along * Along, 0.0f));
		const FVector Outward = (Hip - Centre).GetSafeNormal();
		FVector Bend = FVector::VectorPlaneProject(Up + Outward * 0.5f, Dir).GetSafeNormal();
		if (Bend.IsNearlyZero())
		{
			Bend = Up;
		}
		const FVector Knee = Hip + Dir * Along + Bend * Height;
		const FVector Foot = Hip + Dir * Reach;

		PlaceSegment(Leg.Upper, Hip, Knee);
		PlaceSegment(Leg.Lower, Knee, Foot);
	}
}
