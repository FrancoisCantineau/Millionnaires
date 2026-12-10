#include "OnboardingLesson.h"

bool UOnboardingLesson::IsTeachable() const
{
	return Proofs.ContainsByPredicate([](const FOnboardingTrigger& Trigger) { return Trigger.IsUsable(); });
}
