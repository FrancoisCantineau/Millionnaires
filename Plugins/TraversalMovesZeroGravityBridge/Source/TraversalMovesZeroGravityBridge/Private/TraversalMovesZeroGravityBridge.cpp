#include "TraversalMovesZeroGravityBridge.h"

#include "TraversalMovesComponent.h"
#include "TraversalMovesSubsystem.h"
#include "ZeroGravityMovementComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"

bool UTraversalMovesZeroGravityBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

bool UTraversalMovesZeroGravityBridge::IsBodyWeightless(const UTraversalMovesComponent& Component)
{
	const AActor* Owner = Component.GetOwner();
	const UZeroGravityMovementComponent* Body = Owner ? Owner->FindComponentByClass<UZeroGravityMovementComponent>() : nullptr;
	if (!Body)
	{
		return false;
	}
	// IsFloating is false while a ladder or a hang holds the body: the area decides then.
	return Body->IsFloating() || (Body->IsWeightless() && Body->Response == EZeroGravityResponse::Float);
}

void UTraversalMovesZeroGravityBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UTraversalMovesSubsystem* Moves = UTraversalMovesSubsystem::Get(&InWorld))
	{
		Moves->AddMoveFilter(this, [](const UTraversalMovesComponent& Component, const FGameplayTag& Move)
		{
			return !IsBodyWeightless(Component);
		});
	}
}

void UTraversalMovesZeroGravityBridge::Deinitialize()
{
	if (UTraversalMovesSubsystem* Moves = UTraversalMovesSubsystem::Get(GetWorld()))
	{
		Moves->RemoveMoveFilters(this);
	}
	Super::Deinitialize();
}
