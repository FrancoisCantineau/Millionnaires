#include "OnboardingDeckMapActions.h"

#include "DeckMapSubsystem.h"
#include "OnboardingSubsystem.h"

namespace OnboardingDeckMapPrivate
{
	static const FName Source(TEXT("Onboarding"));

	static UDeckMapSubsystem* GetMap(const FOnboardingContext& Context)
	{
		return Context.Subsystem ? UDeckMapSubsystem::Get(Context.Subsystem->GetWorld()) : nullptr;
	}
}

void UOnboardingAction_MapRoute::Execute_Implementation(const FOnboardingContext& Context) const
{
	if (UDeckMapSubsystem* Map = OnboardingDeckMapPrivate::GetMap(Context))
	{
		if (bClear)
		{
			Map->ClearRouteTarget(OnboardingDeckMapPrivate::Source);
		}
		else if (Target.Anchor.IsSet())
		{
			Map->SetRouteTarget(OnboardingDeckMapPrivate::Source, Target);
		}
	}
}

void UOnboardingAction_MapMarker::Execute_Implementation(const FOnboardingContext& Context) const
{
	if (UDeckMapSubsystem* Map = OnboardingDeckMapPrivate::GetMap(Context))
	{
		if (bRemove)
		{
			Map->RemoveMarker(OnboardingDeckMapPrivate::Source, Marker.Id);
		}
		else if (!Marker.Id.IsNone())
		{
			Map->SetMarker(OnboardingDeckMapPrivate::Source, Marker);
		}
	}
}
