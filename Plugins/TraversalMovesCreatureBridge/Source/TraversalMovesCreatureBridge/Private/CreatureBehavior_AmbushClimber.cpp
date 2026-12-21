#include "CreatureBehavior_AmbushClimber.h"

#include "TraversalMovesCreatureBridge.h"
#include "TraversalMovesCreatureTags.h"
#include "TraversalMovesComponent.h"

#include "CreatureBrainComponent.h"
#include "GameFramework/Pawn.h"

UCreatureBehavior_AmbushClimber::UCreatureBehavior_AmbushClimber()
{
	RequiredStateTags.AddTag(TraversalMovesCreatureTags::State_PreyClimbing);
	CooldownAfterFinish = 4.0f;
	MoodJitter = 0.2f;
}

bool UCreatureBehavior_AmbushClimber::ComputeWaitSpot(FVector& OutSpot) const
{
	const UTraversalMovesComponent* Moves = UTraversalMovesCreatureBridge::GetTargetMoves(GetBrain());
	const APawn* Pawn = GetPawn();
	FVector Destination;
	if (!Moves || !Pawn || !Moves->IsClimbing() || !Moves->GetMoveDestination(Destination))
	{
		return false;
	}
	// A little short of the spot, on the creature's side: it should be the first thing the player sees.
	const FVector Away = (Pawn->GetActorLocation() - Destination).GetSafeNormal2D();
	OutSpot = Destination + Away * WaitDistance;
	return true;
}

float UCreatureBehavior_AmbushClimber::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	if (!Knowledge.Target || !Knowledge.bTargetKnown || Knowledge.DistanceToTarget > MaxDistance)
	{
		return 0.0f;
	}
	FVector Spot;
	return ComputeWaitSpot(Spot) ? Score : 0.0f;
}

void UCreatureBehavior_AmbushClimber::OnEnter_Implementation()
{
	bWaiting = false;
	bHasSpot = ComputeWaitSpot(CurrentSpot);
	if (UCreatureBrainComponent* Brain = GetBrain())
	{
		if (!bHasSpot || !Brain->MoveToLocation(CurrentSpot, Speed, 60.0f))
		{
			Finish();
		}
	}
}

void UCreatureBehavior_AmbushClimber::OnExit_Implementation()
{
	bWaiting = false;
	bHasSpot = false;
}

void UCreatureBehavior_AmbushClimber::OnThink_Implementation(const FCreatureKnowledge& Knowledge)
{
	UCreatureBrainComponent* Brain = GetBrain();
	if (!Brain)
	{
		return;
	}
	FVector Spot;
	if (GetActiveTime() > MaxDuration || !ComputeWaitSpot(Spot))
	{
		// The climb is over (or taking too long): attack, hunt... take over from here.
		Finish();
		return;
	}
	// The player shimmies along the ledge or changes direction on the ladder: follow.
	if (!bHasSpot || FVector::DistSquared(Spot, CurrentSpot) > FMath::Square(150.0f))
	{
		CurrentSpot = Spot;
		bHasSpot = true;
		bWaiting = false;
		Brain->MoveToLocation(CurrentSpot, Speed, 60.0f);
		return;
	}
	if (!Brain->IsMoving())
	{
		bWaiting = true;
		Brain->FaceLocation(Knowledge.TargetLocation);
	}
}

FString UCreatureBehavior_AmbushClimber::GetDebugState() const
{
	return bWaiting ? TEXT("waiting at the end of the climb") : TEXT("running to the end of the climb");
}
