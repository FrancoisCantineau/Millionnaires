#include "RemoteAccessComponent.h"

#include "InteractionInterface.h"

#include "GameFramework/Actor.h"

void URemoteAccessComponent::Use(AActor* Machine)
{
	if (!bEnabled)
	{
		return;
	}
	OnUsed.Broadcast(Machine);
	if (!bInteractWithOwner)
	{
		return;
	}
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}
	if (Owner->Implements<UInteractionInterface>())
	{
		IInteractionInterface::Execute_Interact(Owner, Machine);
		return;
	}
	const TArray<UActorComponent*> Components = Owner->GetComponentsByInterface(UInteractionInterface::StaticClass());
	if (Components.Num() > 0)
	{
		IInteractionInterface::Execute_Interact(Components[0], Machine);
	}
}

FText URemoteAccessComponent::GetLabel() const
{
	if (!Label.IsEmpty())
	{
		return Label;
	}
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return FText::GetEmpty();
	}
	if (Owner->Implements<UInteractionInterface>())
	{
		return IInteractionInterface::Execute_GetInteractionDisplayName(Owner);
	}
	const TArray<UActorComponent*> Components = Owner->GetComponentsByInterface(UInteractionInterface::StaticClass());
	return Components.Num() > 0 ? IInteractionInterface::Execute_GetInteractionDisplayName(Components[0]) : FText::FromString(Owner->GetActorNameOrLabel());
}
