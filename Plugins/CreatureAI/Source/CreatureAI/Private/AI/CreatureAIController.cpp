#include "AI/CreatureAIController.h"
#include "CreatureArchetype.h"
#include "CreatureBrainComponent.h"
#include "CreatureAISettings.h"
#include "CreatureComponent.h"

#include "GameFramework/Pawn.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AISense_Sight.h"

ACreatureAIController::ACreatureAIController()
{
	Brain = CreateDefaultSubobject<UCreatureBrainComponent>(TEXT("CreatureBrain"));
}

UCreatureArchetype* ACreatureAIController::FindArchetype(const APawn* InPawn) const
{
	if (const UCreatureComponent* Creature = UCreatureComponent::FindCreatureComponent(InPawn))
	{
		if (Creature->Archetype)
		{
			return Creature->Archetype;
		}
	}
	return DefaultArchetype;
}

UBehaviorTree* ACreatureAIController::ResolveBehaviorTree(APawn* InPawn) const
{
	// The brain drives creatures; a behavior tree only runs for pawns without archetype.
	return FindArchetype(InPawn) ? nullptr : Super::ResolveBehaviorTree(InPawn);
}

void ACreatureAIController::ApplySenses(const UCreatureArchetype& Archetype)
{
	const FCreatureSenses& Senses = Archetype.Senses;

	SightConfig->SightRadius = Senses.SightRadius;
	SightConfig->LoseSightRadius = Senses.SightRadius * 1.15f;
	SightConfig->PeripheralVisionAngleDegrees = Senses.PeripheralVisionAngle;
	SightConfig->SetMaxAge(Senses.MemoryDuration);
	HearingConfig->HearingRange = Senses.HearingRange;
	HearingConfig->SetMaxAge(Senses.MemoryDuration);

	AIPerceptionComp->ConfigureSense(*SightConfig);
	AIPerceptionComp->ConfigureSense(*HearingConfig);
	AIPerceptionComp->SetSenseEnabled(UAISense_Sight::StaticClass(), Senses.bUseSight);
	AIPerceptionComp->SetSenseEnabled(UAISense_Hearing::StaticClass(), Senses.bUseHearing);
	AIPerceptionComp->RequestStimuliListenerUpdate();
}

void ACreatureAIController::OnPossess(APawn* InPawn)
{
	UCreatureArchetype* Archetype = FindArchetype(InPawn);
	if (Archetype)
	{
		ApplySenses(*Archetype);
	}

	Super::OnPossess(InPawn);

	AIPerceptionComp->OnTargetPerceptionUpdated.AddUniqueDynamic(this, &ACreatureAIController::HandleCreaturePerception);

	if (Archetype)
	{
		const FName ThreatTag = UCreatureAISettings::Get()->ThreatActorTag;
		if (InPawn && !ThreatTag.IsNone())
		{
			InPawn->Tags.AddUnique(ThreatTag);
		}
		Brain->StartBrain(Archetype);
	}
}

void ACreatureAIController::OnUnPossess()
{
	AIPerceptionComp->OnTargetPerceptionUpdated.RemoveDynamic(this, &ACreatureAIController::HandleCreaturePerception);
	Brain->StopBrain();
	Super::OnUnPossess();
}

void ACreatureAIController::HandleCreaturePerception(AActor* Actor, FAIStimulus Stimulus)
{
	if (!Brain || !Brain->IsRunning() || !Stimulus.WasSuccessfullySensed())
	{
		return;
	}
	if (Stimulus.Type == UAISense::GetSenseID<UAISense_Hearing>() && IsValidNoiseSource(Actor))
	{
		Brain->NotifyNoiseHeard(Stimulus.StimulusLocation, Stimulus.Strength, Actor, Stimulus.Tag);
	}
}
