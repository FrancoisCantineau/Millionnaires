#include "TraversalMovesCreatureBridge.h"

#include "TraversalMovesCreatureTags.h"
#include "TraversalMovesComponent.h"

#include "CreatureBrainComponent.h"
#include "Director/CreatureDirectorSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

bool UTraversalMovesCreatureBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTraversalMovesCreatureBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(SyncTimer, FTimerDelegate::CreateUObject(this, &UTraversalMovesCreatureBridge::SyncAll), 0.25f, true);
}

void UTraversalMovesCreatureBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SyncTimer);
	}
	Super::Deinitialize();
}

void UTraversalMovesCreatureBridge::SyncAll()
{
	const UWorld* World = GetWorld();
	const UCreatureDirectorSubsystem* Director = World ? World->GetSubsystem<UCreatureDirectorSubsystem>() : nullptr;
	if (!Director)
	{
		return;
	}
	for (UCreatureBrainComponent* Brain : Director->GetBrains())
	{
		SyncBrain(Brain);
	}
}

UTraversalMovesComponent* UTraversalMovesCreatureBridge::GetTargetMoves(const UCreatureBrainComponent* Brain)
{
	const APawn* Target = Brain ? Brain->GetKnowledge().Target.Get() : nullptr;
	return Target ? Target->FindComponentByClass<UTraversalMovesComponent>() : nullptr;
}

void UTraversalMovesCreatureBridge::SyncBrain(UCreatureBrainComponent* Brain)
{
	if (!Brain)
	{
		return;
	}
	const UTraversalMovesComponent* Moves = GetTargetMoves(Brain);
	const bool bKnown = Brain->GetKnowledge().bTargetKnown;

	if (Moves && bKnown && Moves->IsClimbing()) { Brain->AddStateTag(TraversalMovesCreatureTags::State_PreyClimbing); }
	else { Brain->RemoveStateTag(TraversalMovesCreatureTags::State_PreyClimbing); }

	if (Moves && bKnown && Moves->IsProne()) { Brain->AddStateTag(TraversalMovesCreatureTags::State_PreyProne); }
	else { Brain->RemoveStateTag(TraversalMovesCreatureTags::State_PreyProne); }
}
