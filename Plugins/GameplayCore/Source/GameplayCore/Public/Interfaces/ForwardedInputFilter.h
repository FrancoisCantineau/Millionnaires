#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "InputTriggers.h"

/**
 * Stands between the input router and whoever receives the input (IInputReceiverInterface): it can change an
 * event or keep it. Used to press once instead of holding a key; one at a time.
 */
class IForwardedInputFilter
{
public:
	virtual ~IForwardedInputFilter() = default;

	/** False: the receiver does not get this event. InOutEvent may be changed. */
	virtual bool FilterInput(UObject& Receiver, const FGameplayTag& Tag, ETriggerEvent& InOutEvent) = 0;

	/** What a held input was doing on Actor is over, or never began, whatever the key does. */
	virtual void HandleHoldEnded(const AActor* Actor, const FGameplayTag& Tag) = 0;
};

namespace ForwardedInput
{
	/** Replaces the filter there was. Call ClearFilter before it is destroyed. */
	GAMEPLAYCORE_API void SetFilter(IForwardedInputFilter* Filter);
	/** Does nothing if Filter is no longer the one in use. */
	GAMEPLAYCORE_API void ClearFilter(const IForwardedInputFilter* Filter);

	/** For routers, before each event. */
	GAMEPLAYCORE_API bool Pass(UObject* Receiver, const FGameplayTag& Tag, ETriggerEvent& InOutEvent);

	/** For features used by holding a key, when they stop by themselves (out of breath, out of fuel) or refuse to start. */
	GAMEPLAYCORE_API void NotifyHoldEnded(const AActor* Actor, const FGameplayTag& Tag);
}
