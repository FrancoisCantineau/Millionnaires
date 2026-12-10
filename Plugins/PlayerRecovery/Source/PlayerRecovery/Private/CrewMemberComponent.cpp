#include "CrewMemberComponent.h"

#include "GameFramework/Actor.h"

UCrewMemberComponent::UCrewMemberComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UCrewMemberComponent* UCrewMemberComponent::Find(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UCrewMemberComponent>() : nullptr;
}

void UCrewMemberComponent::MarkDown()
{
	if (!bIsDown)
	{
		bIsDown = true;
		OnDown.Broadcast();
	}
}

void UCrewMemberComponent::MarkRecovered()
{
	if (bIsDown)
	{
		bIsDown = false;
		bIsBeingCarried = false;
		OnRecovered.Broadcast();
	}
}
