#include "OnboardingTypes.h"

#include "OnboardingCondition.h"

bool FOnboardingTrigger::IsUsable() const
{
	switch (Kind)
	{
	case EOnboardingTriggerKind::Event:
		return EventTag.IsValid();
	case EOnboardingTriggerKind::Input:
		return InputTag.IsValid();
	case EOnboardingTriggerKind::Condition:
		return Condition != nullptr && Condition->IsAvailable();
	default:
		return false;
	}
}
