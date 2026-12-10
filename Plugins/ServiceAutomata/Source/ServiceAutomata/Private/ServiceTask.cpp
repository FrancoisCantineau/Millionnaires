#include "ServiceTask.h"

#include "Components/ActorComponent.h"
#include "Engine/World.h"

EServiceTaskStatus UServiceTask::StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester)
{
	return EServiceTaskStatus::Succeeded;
}

EServiceTaskStatus UServiceTask::TickTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester, float DeltaSeconds)
{
	return EServiceTaskStatus::Succeeded;
}

FString UServiceTask::Describe() const
{
	FString Name = GetClass()->GetName();
	Name.RemoveFromStart(TEXT("ServiceTask_"));
	Name.RemoveFromEnd(TEXT("_C"));
	return Name;
}

UWorld* UServiceTask::GetWorld() const
{
	if (HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject))
	{
		return nullptr;
	}
	// Runtime copies are outered to the automaton component.
	if (const UActorComponent* Component = GetTypedOuter<UActorComponent>())
	{
		return Component->GetWorld();
	}
	return nullptr;
}
