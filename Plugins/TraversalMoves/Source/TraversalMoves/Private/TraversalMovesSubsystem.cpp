#include "TraversalMovesSubsystem.h"

#include "TraversalMovesComponent.h"
#include "TraversalRuleVolume.h"

#include "Engine/Engine.h"
#include "Engine/World.h"

UTraversalMovesSubsystem* UTraversalMovesSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UTraversalMovesSubsystem>() : nullptr;
}

bool UTraversalMovesSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTraversalMovesSubsystem::AddMoveFilter(const UObject* Owner, FTraversalMoveFilter Filter)
{
	if (Owner && Filter)
	{
		Filters.Add({ Owner, MoveTemp(Filter) });
	}
}

void UTraversalMovesSubsystem::RemoveMoveFilters(const UObject* Owner)
{
	Filters.RemoveAll([Owner](const FFilterEntry& Entry) { return !Entry.Owner.IsValid() || Entry.Owner.Get() == Owner; });
}

bool UTraversalMovesSubsystem::IsMoveAllowed(const UTraversalMovesComponent& Component, const FGameplayTag& Move, const FVector& Location) const
{
	for (const FFilterEntry& Entry : Filters)
	{
		if (Entry.Owner.IsValid() && Entry.Filter && !Entry.Filter(Component, Move))
		{
			return false;
		}
	}
	for (const TWeakObjectPtr<ATraversalRuleVolume>& Weak : RuleVolumes)
	{
		const ATraversalRuleVolume* Volume = Weak.Get();
		if (Volume && Volume->BlocksMoveAt(Move, Location))
		{
			return false;
		}
	}
	return true;
}

void UTraversalMovesSubsystem::RegisterRuleVolume(ATraversalRuleVolume* Volume)
{
	RuleVolumes.RemoveAll([](const TWeakObjectPtr<ATraversalRuleVolume>& Entry) { return !Entry.IsValid(); });
	RuleVolumes.AddUnique(Volume);
}

void UTraversalMovesSubsystem::UnregisterRuleVolume(ATraversalRuleVolume* Volume)
{
	RuleVolumes.RemoveAll([Volume](const TWeakObjectPtr<ATraversalRuleVolume>& Entry) { return !Entry.IsValid() || Entry.Get() == Volume; });
}

void UTraversalMovesSubsystem::RegisterMover(UTraversalMovesComponent* Component)
{
	Movers.RemoveAll([](const TWeakObjectPtr<UTraversalMovesComponent>& Entry) { return !Entry.IsValid(); });
	Movers.AddUnique(Component);
}

void UTraversalMovesSubsystem::UnregisterMover(UTraversalMovesComponent* Component)
{
	Movers.RemoveAll([Component](const TWeakObjectPtr<UTraversalMovesComponent>& Entry) { return !Entry.IsValid() || Entry.Get() == Component; });
}

TArray<UTraversalMovesComponent*> UTraversalMovesSubsystem::GetMovers() const
{
	TArray<UTraversalMovesComponent*> Result;
	for (const TWeakObjectPtr<UTraversalMovesComponent>& Weak : Movers)
	{
		if (UTraversalMovesComponent* Component = Weak.Get())
		{
			Result.Add(Component);
		}
	}
	return Result;
}
