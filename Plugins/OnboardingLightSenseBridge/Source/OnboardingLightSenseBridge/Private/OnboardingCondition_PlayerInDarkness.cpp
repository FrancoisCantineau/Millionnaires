#include "OnboardingCondition_PlayerInDarkness.h"

#include "GameFramework/Pawn.h"
#include "LightSenseLibrary.h"

bool UOnboardingCondition_PlayerInDarkness::IsMet_Implementation(const FOnboardingContext& Context) const
{
	APawn* Player = Context.Player;
	if (!Player)
	{
		return false;
	}
	const FVector Sample = Player->GetActorLocation() + FVector(0.f, 0.f, SampleHeight);
	// The player is the ignored actor: its own flashlight neither lights nor blocks the sample.
	return ULightSenseLibrary::IsLocationDark(Player, Sample, Threshold, Player);
}
