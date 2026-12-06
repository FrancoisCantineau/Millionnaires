#include "Dispatch/Agents/DispatchAgentComponent.h"
#include "Dispatch/Agents/DispatchAgentProfile.h"
#include "GameFramework/Actor.h"

UDispatchAgentComponent::UDispatchAgentComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FText UDispatchAgentComponent::GetDisplayName() const
{
	if (Profile && !Profile->DisplayName.IsEmpty())
	{
		return Profile->DisplayName;
	}
	return FText::FromString(GetNameSafe(GetOwner()));
}

UTexture2D* UDispatchAgentComponent::GetPortrait() const
{
	return Profile ? Profile->Portrait.Get() : nullptr;
}

FName UDispatchAgentComponent::GetAgentId() const
{
	return Profile ? Profile->AgentId : NAME_None;
}
