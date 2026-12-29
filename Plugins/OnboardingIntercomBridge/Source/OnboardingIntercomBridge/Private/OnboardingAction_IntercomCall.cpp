#include "OnboardingAction_IntercomCall.h"

#include "EngineUtils.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "IntercomStation.h"
#include "IntercomSubsystem.h"
#include "OnboardingAnchorComponent.h"
#include "OnboardingSubsystem.h"
#include "OnboardingTags.h"

DEFINE_LOG_CATEGORY_STATIC(LogOnboardingIntercom, Log, All);

void UOnboardingAction_IntercomCall::Execute_Implementation(const FOnboardingContext& Context) const
{
	UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(Context.Subsystem);
	UWorld* World = Context.Subsystem ? Context.Subsystem->GetWorld() : nullptr;
	if (!Intercom || !World || CallerId.IsNone())
	{
		GiveUp(Context);
		return;
	}
	if (bSkipIfLive && Intercom->HasLiveCallFrom(CallerId))
	{
		return;
	}

	FIntercomCallRequest Request;
	Request.CallerId = CallerId;
	Request.CallerName = CallerName;
	Request.Opening = Opening;
	Request.Answers = Answers;
	Request.Attempts = Attempts;
	Request.bRingsNow = true; // the scenario waits for it

	if (!OriginStationName.IsEmpty())
	{
		for (TActorIterator<AIntercomStation> It(World); It; ++It)
		{
			if (!It->bIsConsole && It->GetStationNameOrDefault().ToString().Equals(OriginStationName, ESearchCase::IgnoreCase))
			{
				Request.OriginStation = *It;
				break;
			}
		}
		if (!Request.OriginStation)
		{
			UE_LOG(LogOnboardingIntercom, Warning, TEXT("No intercom station named '%s': the call comes from the nearest one."), *OriginStationName);
		}
	}
	if (!Request.OriginStation)
	{
		const UOnboardingAnchorComponent* Anchor = OriginAnchor.IsValid() ? Context.Subsystem->FindAnchor(OriginAnchor) : nullptr;
		if (Anchor && Anchor->GetOwner())
		{
			Request.OriginLocation = Anchor->GetOwner()->GetActorLocation();
		}
		else if (Context.Player)
		{
			Request.OriginLocation = Context.Player->GetActorLocation();
		}
	}

	if (Intercom->PlaceCall(Request) == 0)
	{
		UE_LOG(LogOnboardingIntercom, Warning, TEXT("Call from %s not placed (no working console or origin station)."), *CallerId.ToString());
		GiveUp(Context);
	}
}

void UOnboardingAction_IntercomCall::GiveUp(const FOnboardingContext& Context) const
{
	if (!Context.Subsystem)
	{
		return;
	}
	if (!RadioLine.IsEmpty() && Context.Subsystem->GetHintMode() != EOnboardingHintMode::Off)
	{
		Context.Subsystem->Say(RadioLine);
	}
	UGameplayEventBus* Bus = UGameplayEventBus::Get(Context.Subsystem);
	if (Bus && !NoCallCue.IsNone())
	{
		Bus->PublishEventWithDetails(OnboardingTags::Event_Onboarding_Cue, Context.Player, FGameplayTagContainer(), 0.f, NoCallCue);
	}
}
