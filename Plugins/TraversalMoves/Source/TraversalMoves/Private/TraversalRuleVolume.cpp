#include "TraversalRuleVolume.h"

#include "TraversalMovesSubsystem.h"

#include "Components/BrushComponent.h"

ATraversalRuleVolume::ATraversalRuleVolume()
{
	// Only a region to test points against: blocks and overlaps nothing, but keeps a query body so
	// EncompassesPoint can measure against the brush.
	if (UBrushComponent* Brush = GetBrushComponent())
	{
		Brush->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Brush->SetCollisionResponseToAllChannels(ECR_Ignore);
		Brush->SetGenerateOverlapEvents(false);
	}
}

void ATraversalRuleVolume::BeginPlay()
{
	Super::BeginPlay();
	if (UTraversalMovesSubsystem* Subsystem = UTraversalMovesSubsystem::Get(this))
	{
		Subsystem->RegisterRuleVolume(this);
	}
}

void ATraversalRuleVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UTraversalMovesSubsystem* Subsystem = UTraversalMovesSubsystem::Get(this))
	{
		Subsystem->UnregisterRuleVolume(this);
	}
	Super::EndPlay(EndPlayReason);
}

bool ATraversalRuleVolume::BlocksMoveAt(const FGameplayTag& Move, const FVector& Location) const
{
	if (!bEnabled || !Move.IsValid() || !Move.MatchesAny(BlockedMoves))
	{
		return false;
	}
	// EncompassesPoint works on the brush shape even without collision.
	return EncompassesPoint(Location, 0.0f, nullptr);
}
