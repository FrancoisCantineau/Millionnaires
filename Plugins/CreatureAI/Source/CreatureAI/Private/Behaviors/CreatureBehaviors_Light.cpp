#include "Behaviors/CreatureBehaviors_Light.h"
#include "CreatureAITags.h"
#include "CreatureArchetype.h"
#include "CreatureBrainComponent.h"

#include "GameFramework/Pawn.h"
#include "Sound/SoundBase.h"

// --- Freeze in light -------------------------------------------------------------------------

UCreatureBehavior_FreezeInLight::UCreatureBehavior_FreezeInLight()
{
	MinActiveTime = 0.0f;
}

float UCreatureBehavior_FreezeInLight::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	const float Threshold = IsActive() ? UnfreezeIlluminance : FreezeIlluminance;
	const bool bLit = Knowledge.SelfIlluminance >= Threshold;
	const bool bWatched = bAlsoFreezeWhenSeen && Knowledge.bSeenByTarget;
	return (bLit || bWatched) ? Score : 0.0f;
}

void UCreatureBehavior_FreezeInLight::OnEnter_Implementation()
{
	UCreatureBrainComponent* Brain = GetBrain();
	if (!Brain)
	{
		return;
	}
	Brain->SetPoseFrozen(true);
	Brain->AddStateTag(CreatureAITags::State_Frozen);
	if (bAnnounce)
	{
		if (const UCreatureArchetype* Archetype = Brain->GetArchetype())
		{
			Brain->PlayCreatureSound(Archetype->Sounds.Freeze);
		}
		Brain->PublishThreatEvent(CreatureAITags::Event_Threat_Frozen);
	}
}

void UCreatureBehavior_FreezeInLight::OnExit_Implementation()
{
	UCreatureBrainComponent* Brain = GetBrain();
	if (!Brain)
	{
		return;
	}
	Brain->SetPoseFrozen(false);
	Brain->RemoveStateTag(CreatureAITags::State_Frozen);
	if (bAnnounce)
	{
		if (const UCreatureArchetype* Archetype = Brain->GetArchetype())
		{
			Brain->PlayCreatureSound(Archetype->Sounds.Unfreeze);
		}
		Brain->PublishThreatEvent(CreatureAITags::Event_Threat_Moved);
	}
}

FString UCreatureBehavior_FreezeInLight::GetDebugState() const
{
	return FString::Printf(TEXT("frozen (%.2f lux)"), GetKnowledge().SelfIlluminance);
}

// --- Disturb lights --------------------------------------------------------------------------

UCreatureBehavior_DisturbLights::UCreatureBehavior_DisturbLights()
{
	bPassive = true;
}

void UCreatureBehavior_DisturbLights::OnThink_Implementation(const FCreatureKnowledge& Knowledge)
{
	UCreatureBrainComponent* Brain = GetBrain();
	const APawn* Pawn = GetPawn();
	if (!Brain || !Pawn || !Knowledge.Target)
	{
		return;
	}

	const float Time = Now();
	if (NextTime < 0.0f)
	{
		NextTime = Time + FMath::FRandRange(IntervalRange.X, IntervalRange.Y) * 0.5f;
	}
	if (Time < NextTime)
	{
		return;
	}
	if (!Knowledge.bTargetKnown || Knowledge.DistanceToTarget > Radius || (bOnlyWhenUnseen && Knowledge.bSeenByTarget))
	{
		return;
	}

	const float Scale = FMath::Lerp(1.0f, 0.5f, Knowledge.Aggression);
	NextTime = Time + FMath::FRandRange(IntervalRange.X, IntervalRange.Y) * Scale;
	Brain->PublishThreatEvent(CreatureAITags::Event_Threat_Disturb);
}
