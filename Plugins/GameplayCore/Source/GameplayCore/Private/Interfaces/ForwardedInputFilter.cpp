#include "Interfaces/ForwardedInputFilter.h"

namespace ForwardedInput
{
	static IForwardedInputFilter* Current = nullptr;

	void SetFilter(IForwardedInputFilter* Filter)
	{
		Current = Filter;
	}

	void ClearFilter(const IForwardedInputFilter* Filter)
	{
		if (Current == Filter)
		{
			Current = nullptr;
		}
	}

	bool Pass(UObject* Receiver, const FGameplayTag& Tag, ETriggerEvent& InOutEvent)
	{
		return !Current || !Receiver || Current->FilterInput(*Receiver, Tag, InOutEvent);
	}

	void NotifyHoldEnded(const AActor* Actor, const FGameplayTag& Tag)
	{
		if (Current && Actor)
		{
			Current->HandleHoldEnded(Actor, Tag);
		}
	}
}
