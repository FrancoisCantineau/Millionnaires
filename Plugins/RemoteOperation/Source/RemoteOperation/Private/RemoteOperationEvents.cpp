#include "RemoteOperationEvents.h"

#include "Core/GameplayEventContext.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Actor.h"

namespace RemoteOperationEvents
{
	void Publish(const UObject* WorldContext, FGameplayTag Tag, AActor* Sender, AActor* Instigator, const FVector& Location, float Magnitude, FName Name)
	{
		UGameplayEventBus* Bus = UGameplayEventBus::Get(WorldContext);
		if (!Bus || !Tag.IsValid())
		{
			return;
		}
		FEventContext Context;
		Context.EventTag = Tag;
		Context.Sender = Sender;
		Context.Instigator = Instigator;
		Context.Location = Location;
		Context.Magnitude = Magnitude;
		Context.Name = Name;
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		Context.WorldTimeSeconds = World ? World->GetTimeSeconds() : 0.0;
		Bus->Broadcast(Tag, Context);
	}
}
