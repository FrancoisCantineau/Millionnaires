#include "TraversalLadderVolume.h"

#include "TraversalMovesComponent.h"

#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Actor.h"

ATraversalLadderVolume::ATraversalLadderVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetBoxExtent(FVector(30.0f, 35.0f, 200.0f));
	Box->SetCollisionProfileName(TEXT("Trigger"));
	Box->SetGenerateOverlapEvents(true);
	Box->ShapeColor = FColor(255, 170, 40);
	RootComponent = Box;

	ClimbSide = CreateDefaultSubobject<UArrowComponent>(TEXT("ClimbSide"));
	ClimbSide->SetupAttachment(Box);
	ClimbSide->ArrowColor = FColor(255, 170, 40);
	ClimbSide->ArrowSize = 1.5f;
	ClimbSide->SetRelativeLocation(FVector(0.0f, 0.0f, -150.0f));
}

void ATraversalLadderVolume::BeginPlay()
{
	Super::BeginPlay();
	Box->OnComponentBeginOverlap.AddDynamic(this, &ATraversalLadderVolume::HandleBeginOverlap);
	Box->OnComponentEndOverlap.AddDynamic(this, &ATraversalLadderVolume::HandleEndOverlap);

	// Characters already inside when the level starts.
	TArray<AActor*> Inside;
	Box->GetOverlappingActors(Inside);
	for (AActor* Actor : Inside)
	{
		if (UTraversalMovesComponent* Mover = Actor ? Actor->FindComponentByClass<UTraversalMovesComponent>() : nullptr)
		{
			Mover->NotifyLadderOverlap(this, true);
		}
	}
}

void ATraversalLadderVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	TArray<AActor*> Inside;
	if (Box)
	{
		Box->GetOverlappingActors(Inside);
	}
	for (AActor* Actor : Inside)
	{
		if (UTraversalMovesComponent* Mover = Actor ? Actor->FindComponentByClass<UTraversalMovesComponent>() : nullptr)
		{
			Mover->NotifyLadderOverlap(this, false);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ATraversalLadderVolume::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (UTraversalMovesComponent* Mover = OtherActor ? OtherActor->FindComponentByClass<UTraversalMovesComponent>() : nullptr)
	{
		Mover->NotifyLadderOverlap(this, true);
	}
}

void ATraversalLadderVolume::HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (UTraversalMovesComponent* Mover = OtherActor ? OtherActor->FindComponentByClass<UTraversalMovesComponent>() : nullptr)
	{
		Mover->NotifyLadderOverlap(this, false);
	}
}

FVector ATraversalLadderVolume::GetClimbSideDirection() const
{
	return GetActorForwardVector().GetSafeNormal2D();
}

FVector ATraversalLadderVolume::GetRungPlanePoint() const
{
	return Box->GetComponentLocation() - GetClimbSideDirection() * Box->GetScaledBoxExtent().X;
}

FVector ATraversalLadderVolume::GetLateralDirection() const
{
	return GetActorRightVector().GetSafeNormal2D();
}

float ATraversalLadderVolume::GetBottomZ() const
{
	return Box->GetComponentLocation().Z - Box->GetScaledBoxExtent().Z;
}

float ATraversalLadderVolume::GetTopZ() const
{
	return Box->GetComponentLocation().Z + Box->GetScaledBoxExtent().Z;
}

float ATraversalLadderVolume::GetHalfWidth() const
{
	return Box->GetScaledBoxExtent().Y;
}

float ATraversalLadderVolume::GetLateralOffset(const FVector& Location) const
{
	return FVector::DotProduct(Location - Box->GetComponentLocation(), GetLateralDirection());
}

bool ATraversalLadderVolume::IsInside(const FVector& Location, float Margin) const
{
	const FVector Local = Box->GetComponentTransform().InverseTransformPositionNoScale(Location);
	const FVector Extent = Box->GetScaledBoxExtent() + FVector(Margin);
	return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z;
}
