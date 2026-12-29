#include "OnboardingCondition_PlayerHealthBelow.h"

#include "FunctionLibrary/HealthLibrary.h"
#include "GameFramework/Pawn.h"

bool UOnboardingCondition_PlayerHealthBelow::IsMet_Implementation(const FOnboardingContext& Context) const
{
	float Current = 0.f;
	float Max = 0.f;
	return Context.Player && UHealthLibrary::GetHealth(Context.Player, Current, Max) && Max > 0.f && Current > 0.f && Current < Max * Share;
}
