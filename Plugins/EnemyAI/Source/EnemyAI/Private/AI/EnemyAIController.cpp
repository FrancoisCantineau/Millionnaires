#include "AI/EnemyAIController.h"
#include "AI/AIBehaviorTreeSource.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Pawn.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AISense_Sight.h"

AEnemyAIController::AEnemyAIController()
{
	AIPerceptionComp = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerceptionComponent"));

	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = 1500.f;
	SightConfig->LoseSightRadius = 1700.f;
	SightConfig->PeripheralVisionAngleDegrees = 90.f;
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;

	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
	HearingConfig->HearingRange = 2000.f;
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = true;

	AIPerceptionComp->ConfigureSense(*SightConfig);
	AIPerceptionComp->ConfigureSense(*HearingConfig);
	AIPerceptionComp->SetDominantSense(SightConfig->GetSenseImplementation());
	SetPerceptionComponent(*AIPerceptionComp);
}

void AEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	AIPerceptionComp->OnTargetPerceptionUpdated.AddUniqueDynamic(this, &AEnemyAIController::OnTargetPerceptionUpdated);

	if (UBehaviorTree* Tree = ResolveBehaviorTree(InPawn))
	{
		RunBehaviorTree(Tree);
	}
}

UBehaviorTree* AEnemyAIController::ResolveBehaviorTree(APawn* InPawn) const
{
	UBehaviorTree* Tree = BehaviorTreeAsset;
	if (!Tree && InPawn && InPawn->Implements<UAIBehaviorTreeSource>())
	{
		Tree = IAIBehaviorTreeSource::Execute_GetBehaviorTree(InPawn);
	}
	return Tree;
}

void AEnemyAIController::OnUnPossess()
{
	AIPerceptionComp->OnTargetPerceptionUpdated.RemoveDynamic(this, &AEnemyAIController::OnTargetPerceptionUpdated);
	Super::OnUnPossess();
}

bool AEnemyAIController::IsValidTarget(const AActor* Actor) const
{
	if (!Actor || Actor == GetPawn())
	{
		return false;
	}
	if (!bOnlyPerceivePlayers)
	{
		return true;
	}
	const APawn* TargetPawn = Cast<APawn>(Actor);
	return TargetPawn && TargetPawn->IsPlayerControlled();
}

bool AEnemyAIController::IsValidNoiseSource(const AActor* Actor) const
{
	if (!Actor || Actor == GetPawn())
	{
		return false;
	}
	const APawn* NoisyPawn = Cast<APawn>(Actor);
	return !NoisyPawn || !Cast<AEnemyAIController>(NoisyPawn->GetController());
}

void AEnemyAIController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	UBlackboardComponent* BB = GetBlackboardComponent();
	const bool bNoise = Stimulus.Type == UAISense::GetSenseID<UAISense_Hearing>();
	if (!BB || !(bNoise ? IsValidNoiseSource(Actor) : IsValidTarget(Actor)))
	{
		return;
	}

	if (Stimulus.Type == UAISense::GetSenseID<UAISense_Sight>())
	{
		if (Stimulus.WasSuccessfullySensed())
		{
			BB->SetValueAsObject(TargetActorKeyName, Actor);
			BB->SetValueAsVector(LastKnownLocationKeyName, Stimulus.StimulusLocation);
			BB->SetValueAsBool(TargetVisibleKeyName, true);
			BB->SetValueAsFloat(ConfidenceKeyName, 1.0f);
		}
		else
		{
			BB->SetValueAsVector(LastKnownLocationKeyName, Stimulus.StimulusLocation);
			BB->SetValueAsBool(TargetVisibleKeyName, false);
			BB->SetValueAsFloat(ConfidenceKeyName, ConfidenceOnSightLoss);
		}
	}
	else if (bNoise)
	{
		if (Stimulus.WasSuccessfullySensed())
		{
			BB->SetValueAsVector(LastKnownLocationKeyName, Stimulus.StimulusLocation);
			BB->SetValueAsBool(TargetVisibleKeyName, false);
			BB->SetValueAsFloat(ConfidenceKeyName, ConfidenceOnNoise);
		}
	}
}
