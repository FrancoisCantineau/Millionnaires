#include "Interfaces/ActionGateInterface.h"

#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"

bool IActionGateInterface::CanActorPerform(const AActor* Actor, const FGameplayTag& ActionTag)
{
	if (!Actor || !ActionTag.IsValid())
	{
		return true;
	}

	// Cast<> to an interface needs a non-const object; nothing is modified here.
	if (const IActionGateInterface* ActorGate = Cast<IActionGateInterface>(const_cast<AActor*>(Actor)))
	{
		if (!ActorGate->CanPerformAction(ActionTag))
		{
			return false;
		}
	}

	for (UActorComponent* Component : Actor->GetComponents())
	{
		if (const IActionGateInterface* Gate = Cast<IActionGateInterface>(Component))
		{
			if (!Gate->CanPerformAction(ActionTag))
			{
				return false;
			}
		}
	}

	return true;
}
