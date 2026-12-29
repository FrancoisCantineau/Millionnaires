#include "CreatureBehaviors_Wounded.h"

#include "CreatureAITags.h"
#include "CreatureArchetype.h"
#include "CreatureBrainComponent.h"
#include "CreatureSpotFinder.h"

#include "GameFramework/Pawn.h"
#include "NavigationSystem.h"

UCreatureBehavior_Stagger::UCreatureBehavior_Stagger()
{
	BlockedByStateTags.AddTag(CreatureAITags::State_Frozen);
}

void UCreatureBehavior_Stagger::Stagger(float Duration)
{
	Until = Now() + Duration;
}

float UCreatureBehavior_Stagger::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	return Now() < Until ? 1100.f : 0.f;
}

UCreatureBehavior_FleeWounded::UCreatureBehavior_FleeWounded()
{
	// Light still stops a creature that fears it: cornering it with the flashlight is a way to finish it.
	BlockedByStateTags.AddTag(CreatureAITags::State_Frozen);
}

void UCreatureBehavior_FleeWounded::Flee(float Duration)
{
	Until = Now() + Duration;
}

float UCreatureBehavior_FleeWounded::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	return Now() < Until ? 900.f : 0.f;
}

void UCreatureBehavior_FleeWounded::OnEnter_Implementation()
{
	NextSearch = 0.f;
}

bool UCreatureBehavior_FleeWounded::RunToCover(const FCreatureKnowledge& Knowledge)
{
	UCreatureBrainComponent* Brain = GetBrain();
	APawn* Pawn = GetPawn();
	if (!Brain || !Pawn)
	{
		return false;
	}
	FCreatureSpotQuery Query;
	Query.Center = Pawn->GetActorLocation();
	Query.Viewer = Knowledge.Target;
	Query.Querier = Pawn;
	Query.MinDistance = 600.f;
	Query.MaxDistance = 3000.f;
	Query.bHiddenByWallsOnly = true;
	Query.bMustBeDark = false;
	Query.WeightFar = 1.5f;
	Query.WeightNearQuerier = 0.f;
	Query.MaxPathLength = 6000.f;
	if (const UCreatureArchetype* Archetype = Brain->GetArchetype(); Archetype && Archetype->bTerritorial)
	{
		Query.Territory = Brain->GetTerritory();
	}
	FCreatureSpot Spot;
	if (UCreatureSpotFinder::FindSpot(Pawn, Query, Spot))
	{
		return Brain->MoveToLocation(Spot.Location, ECreatureSpeed::Sprint, 80.f);
	}
	// Nowhere to hide: just away from the danger.
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const FVector From = Knowledge.Target ? Knowledge.Target->GetActorLocation() : Knowledge.TargetLocation;
	const FVector Away = Pawn->GetActorLocation() + (Pawn->GetActorLocation() - From).GetSafeNormal2D() * 1200.f;
	FNavLocation Goal;
	return NavSys && NavSys->GetRandomReachablePointInRadius(Away, 600.f, Goal)
		&& Brain->MoveToLocation(Goal.Location, ECreatureSpeed::Sprint, 80.f);
}

void UCreatureBehavior_FleeWounded::OnThink_Implementation(const FCreatureKnowledge& Knowledge)
{
	const UCreatureBrainComponent* Brain = GetBrain();
	if (!Brain || Brain->IsMoving() || Now() < NextSearch)
	{
		return;
	}
	// Safe where it is: it licks its wounds. Found again: it runs again.
	if (NextSearch > 0.f && !Knowledge.bSeenByTarget && Knowledge.DistanceToTarget > 500.f)
	{
		return;
	}
	NextSearch = Now() + 1.f;
	RunToCover(Knowledge);
}

void UCreatureBehavior_FleeWounded::OnExit_Implementation()
{
	// Time is up (not cut short by light or a blow): it no longer hides.
	if (UCreatureBrainComponent* Brain = GetBrain(); Brain && Now() >= Until)
	{
		Brain->AddStateTag(CreatureAITags::State_Emboldened);
	}
}
