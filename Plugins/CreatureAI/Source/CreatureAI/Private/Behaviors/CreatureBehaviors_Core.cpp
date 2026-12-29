#include "Behaviors/CreatureBehaviors_Core.h"
#include "CreatureAIModule.h"
#include "CreatureAITags.h"
#include "CreatureArchetype.h"
#include "CreatureBrainComponent.h"
#include "CreatureTerritoryVolume.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "AIController.h"
#include "Animation/AnimMontage.h"
#include "Sound/SoundBase.h"
#include "FunctionLibrary/HealthLibrary.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "LightSenseLibrary.h"
#include "NavigationSystem.h"

// --- Wander ----------------------------------------------------------------------------------

float UCreatureBehavior_Wander::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	return Score;
}

void UCreatureBehavior_Wander::OnEnter_Implementation()
{
	bMoving = false;
	PauseUntil = Now() + FMath::FRandRange(0.0f, 1.0f);
}

bool UCreatureBehavior_Wander::PickNextPoint()
{
	APawn* Pawn = GetPawn();
	UWorld* World = GetWorld();
	UNavigationSystemV1* NavSys = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
	if (!Pawn || !NavSys)
	{
		return false;
	}

	const ACreatureTerritoryVolume* Territory = GetBrain()->GetTerritory();
	const FVector Origin = Territory ? Territory->GetTerritoryBox().GetCenter() : Pawn->GetActorLocation();

	bool bFound = false;
	float BestLux = TNumericLimits<float>::Max();
	const int32 Tries = bPreferDark ? 4 : 1;
	for (int32 i = 0; i < Tries; ++i)
	{
		FNavLocation Candidate;
		if (!NavSys->GetRandomReachablePointInRadius(Origin, Radius, Candidate))
		{
			continue;
		}
		if (Territory && !Territory->ContainsPoint(Candidate.Location))
		{
			continue;
		}
		const float Lux = bPreferDark ? ULightSenseLibrary::GetIlluminanceAt(Pawn, Candidate.Location + FVector(0.0f, 0.0f, 100.0f), Pawn) : 0.0f;
		if (!bFound || Lux < BestLux)
		{
			bFound = true;
			BestLux = Lux;
			Goal = Candidate.Location;
		}
	}
	return bFound;
}

void UCreatureBehavior_Wander::OnThink_Implementation(const FCreatureKnowledge& Knowledge)
{
	UCreatureBrainComponent* Brain = GetBrain();
	if (!Brain)
	{
		return;
	}

	if (bMoving)
	{
		if (!Brain->IsMoving())
		{
			bMoving = false;
			PauseUntil = Now() + FMath::FRandRange(PauseRange.X, PauseRange.Y);
		}
		return;
	}

	if (Now() >= PauseUntil && PickNextPoint())
	{
		bMoving = Brain->MoveToLocation(Goal, Speed, 60.0f);
		if (!bMoving)
		{
			PauseUntil = Now() + 1.0f;
		}
	}
}

FString UCreatureBehavior_Wander::GetDebugState() const
{
	return bMoving ? TEXT("roaming") : TEXT("pausing");
}

// --- Hunt ------------------------------------------------------------------------------------

float UCreatureBehavior_Hunt::GetStopDistance() const
{
	if (StopDistance > 0.0f)
	{
		return StopDistance;
	}
	const UCreatureBrainComponent* Brain = GetBrain();
	const UCreatureArchetype* Archetype = Brain ? Brain->GetArchetype() : nullptr;
	return Archetype ? Archetype->Attack.Range * 0.9f : 120.0f;
}

float UCreatureBehavior_Hunt::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	if (!Knowledge.bTargetKnown || Knowledge.DistanceToTarget <= GetStopDistance())
	{
		return 0.0f;
	}
	return Score * (0.5f + 0.5f * Knowledge.Aggression);
}

void UCreatureBehavior_Hunt::OnEnter_Implementation()
{
	RepathTimer = 0.0f;
	if (UCreatureBrainComponent* Brain = GetBrain())
	{
		Brain->AddStateTag(CreatureAITags::State_Hunting);
		Brain->PublishThreatEvent(CreatureAITags::Event_Threat_Hunting);
	}
}

void UCreatureBehavior_Hunt::OnExit_Implementation()
{
	if (UCreatureBrainComponent* Brain = GetBrain())
	{
		Brain->RemoveStateTag(CreatureAITags::State_Hunting);
	}
}

void UCreatureBehavior_Hunt::OnThink_Implementation(const FCreatureKnowledge& Knowledge)
{
	UCreatureBrainComponent* Brain = GetBrain();
	if (!Brain)
	{
		return;
	}

	RepathTimer -= Brain->GetArchetype() ? Brain->GetArchetype()->ThinkInterval : 0.1f;
	if (RepathTimer > 0.0f && Brain->IsMoving())
	{
		return;
	}
	RepathTimer = RepathInterval;

	const ECreatureSpeed Mode = Knowledge.Aggression >= SprintAggression ? ECreatureSpeed::Sprint : Speed;
	Brain->MoveToLocation(Knowledge.TargetLocation, Mode, GetStopDistance());
}

// --- Attack ----------------------------------------------------------------------------------

UCreatureBehavior_Attack::UCreatureBehavior_Attack()
{
	MinActiveTime = 0.0f;
}

float UCreatureBehavior_Attack::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	const UCreatureBrainComponent* Brain = GetBrain();
	const UCreatureArchetype* Archetype = Brain ? Brain->GetArchetype() : nullptr;
	if (!Archetype || !Knowledge.Target)
	{
		return 0.0f;
	}
	if (IsActive())
	{
		return Score; // finish the swing
	}
	if (!Knowledge.bTargetKnown || Knowledge.DistanceToTarget > Archetype->Attack.Range)
	{
		return 0.0f;
	}
	return Score;
}

void UCreatureBehavior_Attack::OnEnter_Implementation()
{
	UCreatureBrainComponent* Brain = GetBrain();
	const UCreatureArchetype* Archetype = Brain ? Brain->GetArchetype() : nullptr;
	if (!Archetype)
	{
		Finish(0.5f);
		return;
	}

	bHasToken = Brain->AcquireToken(CreatureAITags::Token_Attack);
	if (!bHasToken)
	{
		Finish(0.75f); // someone else is attacking: try again shortly
		return;
	}

	Phase = EPhase::Windup;
	PhaseTime = 0.0f;
	SetLocked(true);

	Brain->StopMoving();
	if (APawn* Target = GetKnowledge().Target)
	{
		Brain->FaceActor(Target);
	}
	if (ACharacter* Character = Cast<ACharacter>(GetPawn()))
	{
		if (Archetype->Attack.Montage)
		{
			Character->PlayAnimMontage(Archetype->Attack.Montage);
		}
	}
	Brain->PlayCreatureSound(Archetype->Sounds.Attack);
}

void UCreatureBehavior_Attack::OnExit_Implementation()
{
	if (bHasToken)
	{
		if (UCreatureBrainComponent* Brain = GetBrain())
		{
			Brain->ReleaseToken(CreatureAITags::Token_Attack);
		}
		bHasToken = false;
	}
}

void UCreatureBehavior_Attack::OnTick_Implementation(float DeltaTime)
{
	UCreatureBrainComponent* Brain = GetBrain();
	const UCreatureArchetype* Archetype = Brain ? Brain->GetArchetype() : nullptr;
	if (!Archetype || !bHasToken)
	{
		return;
	}

	PhaseTime += DeltaTime;
	if (Phase == EPhase::Windup && PhaseTime >= Archetype->Attack.WindupTime)
	{
		Hit();
		Phase = EPhase::Recovery;
		PhaseTime = 0.0f;
	}
	else if (Phase == EPhase::Recovery && PhaseTime >= Archetype->Attack.RecoveryTime)
	{
		Finish(Archetype->Attack.Cooldown);
	}
}

void UCreatureBehavior_Attack::Hit()
{
	UCreatureBrainComponent* Brain = GetBrain();
	const UCreatureArchetype* Archetype = Brain ? Brain->GetArchetype() : nullptr;
	APawn* Pawn = GetPawn();
	APawn* Target = GetKnowledge().Target;
	if (!Archetype || !Pawn || !Target)
	{
		return;
	}

	const float Distance = FVector::Dist(Pawn->GetActorLocation(), Target->GetActorLocation());
	if (Distance > Archetype->Attack.Range * HitRangeTolerance)
	{
		return; // the player got away
	}

	if (Archetype->Attack.AbilityEventTag.IsValid())
	{
		FGameplayEventData Payload;
		Payload.Instigator = Pawn;
		Payload.Target = Target;
		Payload.EventTag = Archetype->Attack.AbilityEventTag;
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Pawn, Archetype->Attack.AbilityEventTag, Payload);
	}
	else if (Archetype->Attack.Damage > 0.0f)
	{
		UHealthLibrary::ChangeHealth(Target, -Archetype->Attack.Damage);
	}

	Brain->PublishThreatEvent(CreatureAITags::Event_Threat_Attack);
	for (const FGameplayTag& Tag : StatesClearedAfterHit)
	{
		Brain->RemoveStateTag(Tag);
	}
}

FString UCreatureBehavior_Attack::GetDebugState() const
{
	return Phase == EPhase::Windup ? TEXT("wind-up") : TEXT("recovery");
}

// --- Investigate noise -----------------------------------------------------------------------

UCreatureBehavior_InvestigateNoise::UCreatureBehavior_InvestigateNoise()
{
	CooldownAfterFinish = 1.0f;
}

float UCreatureBehavior_InvestigateNoise::GetNoiseWorldTime(const FCreatureKnowledge& Knowledge) const
{
	return Now() - Knowledge.TimeSinceNoise;
}

float UCreatureBehavior_InvestigateNoise::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	if (Knowledge.TimeSinceNoise > Memory)
	{
		return 0.0f;
	}
	const bool bNewNoise = GetNoiseWorldTime(Knowledge) > HandledNoiseTime + 0.05f;
	if (!bNewNoise && !IsActive())
	{
		return 0.0f;
	}
	return Score * FMath::Clamp(Knowledge.NoiseLoudness * 2.0f, 0.5f, 1.5f);
}

void UCreatureBehavior_InvestigateNoise::GoToNoise(const FCreatureKnowledge& Knowledge)
{
	HandledNoiseTime = GetNoiseWorldTime(Knowledge);
	NoiseGoal = Knowledge.NoiseLocation;
	bArrived = false;
	LooksDone = 0;
	LookTimer = 0.0f;
	if (UCreatureBrainComponent* Brain = GetBrain())
	{
		const ECreatureSpeed Mode = Knowledge.NoiseLoudness >= RunLoudness ? ECreatureSpeed::Run : ECreatureSpeed::Walk;
		if (!Brain->MoveToLocation(NoiseGoal, Mode, 100.0f))
		{
			bArrived = true; // unreachable: look toward it instead
			Brain->FaceLocation(NoiseGoal);
		}
	}
}

void UCreatureBehavior_InvestigateNoise::OnEnter_Implementation()
{
	GoToNoise(GetKnowledge());
}

void UCreatureBehavior_InvestigateNoise::OnThink_Implementation(const FCreatureKnowledge& Knowledge)
{
	UCreatureBrainComponent* Brain = GetBrain();
	const APawn* Pawn = GetPawn();
	if (!Brain || !Pawn)
	{
		return;
	}

	if (GetNoiseWorldTime(Knowledge) > HandledNoiseTime + 0.05f)
	{
		GoToNoise(Knowledge); // a newer noise
		return;
	}

	if (!bArrived)
	{
		bArrived = !Brain->IsMoving();
		return;
	}

	const float Step = Brain->GetArchetype() ? Brain->GetArchetype()->ThinkInterval : 0.1f;
	LookTimer -= Step;
	if (LookTimer > 0.0f)
	{
		return;
	}
	if (LooksDone >= LookArounds)
	{
		if (!Knowledge.bTargetKnown)
		{
			Brain->RememberSearchedPlace(NoiseGoal); // nothing here: the same trick works less well next time
		}
		Finish();
		return;
	}
	const float Yaw = FMath::FRandRange(-160.0f, 160.0f);
	const FVector Direction = Pawn->GetActorRotation().RotateVector(FRotator(0.0f, Yaw, 0.0f).Vector());
	Brain->FaceLocation(Pawn->GetActorLocation() + Direction * 500.0f);
	++LooksDone;
	LookTimer = LookDuration;
}

FString UCreatureBehavior_InvestigateNoise::GetDebugState() const
{
	return bArrived ? FString::Printf(TEXT("looking %d/%d"), LooksDone, LookArounds) : TEXT("going to noise");
}
