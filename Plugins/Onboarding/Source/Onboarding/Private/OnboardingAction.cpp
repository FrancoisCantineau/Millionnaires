#include "OnboardingAction.h"

#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "OnboardingSubsystem.h"
#include "Sound/SoundBase.h"

void UOnboardingAction::Execute_Implementation(const FOnboardingContext& Context) const
{
}

void UOnboardingAction_Say::Execute_Implementation(const FOnboardingContext& Context) const
{
	if (Context.Subsystem && Context.Subsystem->GetHintMode() != EOnboardingHintMode::Off)
	{
		Context.Subsystem->Say(Line);
	}
}

void UOnboardingAction_PublishEvent::Execute_Implementation(const FOnboardingContext& Context) const
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(Context.Subsystem))
	{
		if (EventTag.IsValid())
		{
			Bus->PublishEventWithDetails(EventTag, Context.Player, AdditionalTags, Magnitude, Name);
		}
	}
}

void UOnboardingAction_OpenLessons::Execute_Implementation(const FOnboardingContext& Context) const
{
	if (Context.Subsystem)
	{
		for (const FGameplayTag& Lesson : Lessons)
		{
			Context.Subsystem->OpenLesson(Lesson);
		}
	}
}

void UOnboardingAction_LearnLessons::Execute_Implementation(const FOnboardingContext& Context) const
{
	if (Context.Subsystem)
	{
		for (const FGameplayTag& Lesson : Lessons)
		{
			Context.Subsystem->LearnLesson(Lesson);
		}
	}
}

void UOnboardingAction_Highlight::Execute_Implementation(const FOnboardingContext& Context) const
{
	if (!Context.Subsystem)
	{
		return;
	}
	// Inside a lesson the highlight belongs to it (ends with it); in a beat, to the beat.
	const FName Owner = Context.LessonTag.IsValid() ? Context.LessonTag.GetTagName() : FName(TEXT("Beat"));
	for (const FGameplayTag& Anchor : Anchors)
	{
		Context.Subsystem->SetAnchorHighlighted(Anchor, bOn, Owner);
	}
}

void UOnboardingAction_PlaySound::Execute_Implementation(const FOnboardingContext& Context) const
{
	if (USoundBase* Loaded = Sound.LoadSynchronous())
	{
		UGameplayStatics::PlaySound2D(Context.Subsystem, Loaded, Volume);
	}
}
