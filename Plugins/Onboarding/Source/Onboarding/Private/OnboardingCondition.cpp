#include "OnboardingCondition.h"

#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "OnboardingAnchorComponent.h"
#include "OnboardingSubsystem.h"

bool UOnboardingCondition::IsMet_Implementation(const FOnboardingContext& Context) const
{
	return false;
}

bool UOnboardingCondition_LessonsLearned::IsMet_Implementation(const FOnboardingContext& Context) const
{
	if (!Context.Subsystem || Lessons.IsEmpty())
	{
		return false;
	}
	for (const FGameplayTag& Lesson : Lessons)
	{
		const bool bLearned = Context.Subsystem->IsLessonLearned(Lesson);
		if (bAll && !bLearned)
		{
			return false;
		}
		if (!bAll && bLearned)
		{
			return true;
		}
	}
	return bAll;
}

bool UOnboardingCondition_PlayerStill::IsMet_Implementation(const FOnboardingContext& Context) const
{
	return Context.Player && Context.Player->GetVelocity().Size() <= MaxSpeed;
}

bool UOnboardingCondition_NearAnchor::IsMet_Implementation(const FOnboardingContext& Context) const
{
	const UOnboardingAnchorComponent* Target = Context.Subsystem ? Context.Subsystem->FindAnchor(Anchor) : nullptr;
	const AActor* Owner = Target ? Target->GetOwner() : nullptr;
	if (!Owner || !Context.Player)
	{
		return false;
	}
	const FVector ToAnchor = Owner->GetActorLocation() - Context.Player->GetActorLocation();
	if (ToAnchor.SizeSquared() > FMath::Square(Radius))
	{
		return false;
	}
	if (!bMustLookAt)
	{
		return true;
	}
	const FRotator View = Context.Player->GetController() ? Context.Player->GetController()->GetControlRotation() : Context.Player->GetActorRotation();
	return FVector::DotProduct(View.Vector(), ToAnchor.GetSafeNormal()) >= 0.8f;
}

bool UOnboardingCondition_BeforeBeat::IsMet_Implementation(const FOnboardingContext& Context) const
{
	return Context.Subsystem && !Context.Subsystem->HasReachedBeat(BeatId);
}

bool UOnboardingCondition_Not::IsMet_Implementation(const FOnboardingContext& Context) const
{
	return Condition && !Condition->IsMet(Context);
}

bool UOnboardingCondition_Not::IsAvailable() const
{
	return Condition && Condition->IsAvailable();
}

void UOnboardingCondition_Not::GetWatchedEvents(FGameplayTagContainer& OutEvents) const
{
	if (Condition)
	{
		Condition->GetWatchedEvents(OutEvents);
	}
}

bool UOnboardingCondition_BetweenEvents::IsMet_Implementation(const FOnboardingContext& Context) const
{
	if (!Context.Subsystem)
	{
		return false;
	}
	double LastSince = -1.0;
	for (const FGameplayTag& EventTag : Since)
	{
		LastSince = FMath::Max(LastSince, Context.Subsystem->GetLastEventTime(EventTag));
	}
	if (LastSince < 0.0 || (ForSeconds > 0.f && Context.Subsystem->GetPlaySeconds() - LastSince >= ForSeconds))
	{
		return false;
	}
	for (const FGameplayTag& EventTag : Until)
	{
		if (Context.Subsystem->GetLastEventTime(EventTag) > LastSince)
		{
			return false;
		}
	}
	return true;
}

bool UOnboardingCondition_BetweenEvents::IsAvailable() const
{
	return !Since.IsEmpty();
}

void UOnboardingCondition_BetweenEvents::GetWatchedEvents(FGameplayTagContainer& OutEvents) const
{
	OutEvents.AppendTags(Since);
	OutEvents.AppendTags(Until);
}
