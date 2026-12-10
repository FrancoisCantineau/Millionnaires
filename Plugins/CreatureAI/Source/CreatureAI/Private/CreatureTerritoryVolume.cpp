#include "CreatureTerritoryVolume.h"

#include "Components/BrushComponent.h"
#include "Engine/CollisionProfile.h"

ACreatureTerritoryVolume::ACreatureTerritoryVolume(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	if (UBrushComponent* Brush = GetBrushComponent())
	{
		Brush->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Brush->SetGenerateOverlapEvents(false);
	}
	SetActorHiddenInGame(true);
}

FBox ACreatureTerritoryVolume::GetTerritoryBox() const
{
	if (const UBrushComponent* Brush = GetBrushComponent())
	{
		return Brush->Bounds.GetBox();
	}
	return FBox(GetActorLocation() - FVector(100.0f), GetActorLocation() + FVector(100.0f));
}

bool ACreatureTerritoryVolume::ContainsPoint(FVector Point, float Margin) const
{
	return GetTerritoryBox().ExpandBy(Margin).IsInsideOrOn(Point);
}

FVector ACreatureTerritoryVolume::GetRandomPointInside() const
{
	const FBox Box = GetTerritoryBox();
	return FMath::RandPointInBox(Box);
}
