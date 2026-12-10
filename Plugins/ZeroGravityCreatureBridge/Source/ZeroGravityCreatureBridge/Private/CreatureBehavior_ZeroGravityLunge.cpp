#include "CreatureBehavior_ZeroGravityLunge.h"

#include "ZeroGravityCreatureTags.h"
#include "ZeroGravityMovementComponent.h"

#include "CreatureArchetype.h"
#include "CreatureBrainComponent.h"
#include "GameFramework/Pawn.h"

UCreatureBehavior_ZeroGravityLunge::UCreatureBehavior_ZeroGravityLunge()
{
	RequiredStateTags.AddTag(ZeroGravityCreatureTags::State_Weightless);
	CooldownAfterFinish = 5.0f;
	LockedInterruptScore = 1000.0f;
}

float UCreatureBehavior_ZeroGravityLunge::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	const APawn* Pawn = GetPawn();
	if (!Pawn || !Knowledge.Target || !Knowledge.bTargetKnown || (bRequireSight && !Knowledge.bCanSeeTarget))
	{
		return 0.0f;
	}
	if (Knowledge.DistanceToTarget < MinDistance || Knowledge.DistanceToTarget > MaxDistance)
	{
		return 0.0f;
	}
	if (!Pawn->FindComponentByClass<UZeroGravityMovementComponent>())
	{
		return 0.0f;
	}
	return Score;
}

void UCreatureBehavior_ZeroGravityLunge::OnEnter_Implementation()
{
	bLaunched = false;
	SetLocked(true);
	if (UCreatureBrainComponent* Brain = GetBrain())
	{
		Brain->StopMoving();
		Brain->FaceLocation(GetKnowledge().TargetLocation);
	}
	if (WindupTime <= 0.0f)
	{
		Launch();
	}
}

void UCreatureBehavior_ZeroGravityLunge::OnTick_Implementation(float DeltaTime)
{
	if (!bLaunched)
	{
		if (UCreatureBrainComponent* Brain = GetBrain())
		{
			Brain->FaceLocation(GetKnowledge().TargetLocation);
		}
		if (GetActiveTime() >= WindupTime)
		{
			Launch();
		}
		return;
	}
	if (GetActiveTime() >= WindupTime + FlightTime)
	{
		SetLocked(false);
		Finish();
	}
}

void UCreatureBehavior_ZeroGravityLunge::Launch()
{
	bLaunched = true;
	APawn* Pawn = GetPawn();
	UZeroGravityMovementComponent* Body = Pawn ? Pawn->FindComponentByClass<UZeroGravityMovementComponent>() : nullptr;
	if (!Body)
	{
		SetLocked(false);
		Finish();
		return;
	}

	// Where the player is now if seen, else where the creature believes it is.
	const FCreatureKnowledge& Knowledge = GetKnowledge();
	const FVector Goal = (Knowledge.bCanSeeTarget && Knowledge.Target ? Knowledge.Target->GetActorLocation() : Knowledge.TargetLocation)
		+ FVector(0.0, 0.0, AimHeight);
	Body->PushOff(Goal - Pawn->GetActorLocation(), LungeSpeed);

	if (UCreatureBrainComponent* Brain = GetBrain())
	{
		if (const UCreatureArchetype* Archetype = Brain->GetArchetype())
		{
			Brain->PlayCreatureSound(Archetype->Sounds.Attack);
		}
	}
}

void UCreatureBehavior_ZeroGravityLunge::OnExit_Implementation()
{
	SetLocked(false);
	if (UCreatureBrainComponent* Brain = GetBrain())
	{
		Brain->ClearFacing();
	}
}

FString UCreatureBehavior_ZeroGravityLunge::GetDebugState() const
{
	return bLaunched ? TEXT("in flight") : TEXT("winding up");
}
