#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

class AActor;

namespace RemoteOperationEvents
{
	/** Publishes a Remote Operation event on the gameplay event bus (no-op without a bus). */
	void Publish(const UObject* WorldContext, FGameplayTag Tag, AActor* Sender, AActor* Instigator, const FVector& Location, float Magnitude = 0.0f, FName Name = NAME_None);
}
