#include "HoldToToggle.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "InputActionValue.h"
#include "Interfaces/InputReceiverInterface.h"

namespace HoldToTogglePrivate
{
	constexpr float StillSpeed = 10.f;
	/** Longer than the time to start moving, or to crouch. */
	constexpr double IdleSeconds = 1.0;
}

void FHoldToToggle::SetActions(const TArray<FAccessibilityHoldAction>& InActions)
{
	ReleaseAll();
	Actions.Reset();
	for (const FAccessibilityHoldAction& Wanted : InActions)
	{
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(Wanted.Action, /*ErrorIfNotFound*/ false);
		if (Tag.IsValid())
		{
			FAction& Action = Actions.AddDefaulted_GetRef();
			Action.Tag = Tag;
			Action.bEndsWhenStill = Wanted.bEndsWhenStill;
			Action.bEndsWhenStanding = Wanted.bEndsWhenStanding;
		}
	}
}

bool FHoldToToggle::FilterInput(UObject& Receiver, const FGameplayTag& Tag, ETriggerEvent& InOutEvent)
{
	// Only what a body does: a terminal or a machine driven from afar has its own keys.
	APawn* Pawn = Cast<APawn>(&Receiver);
	FAction* Action = Pawn ? Actions.FindByPredicate([&Tag](const FAction& Other) { return Other.Tag == Tag; }) : nullptr;
	if (!Action)
	{
		return true;
	}
	if (Action->Pawn != Pawn)
	{
		// Another body: what the old one was doing ends there.
		Release(*Action);
		Action->Pawn = Pawn;
		Action->bKeyDown = false;
	}

	if (InOutEvent == ETriggerEvent::Completed || InOutEvent == ETriggerEvent::Canceled)
	{
		Action->bKeyDown = false;
		return false; // letting go means nothing any more
	}
	// An input asset may send Triggered without Started.
	const bool bPressed = InOutEvent == ETriggerEvent::Started || !Action->bKeyDown;
	if (!bPressed)
	{
		return Action->bOn;
	}
	Action->bKeyDown = true;
	Action->bOn = !Action->bOn;
	Action->IdleSince = 0.0;
	InOutEvent = Action->bOn ? ETriggerEvent::Started : ETriggerEvent::Completed;
	return true;
}

void FHoldToToggle::HandleHoldEnded(const AActor* Actor, const FGameplayTag& Tag)
{
	for (FAction& Action : Actions)
	{
		if (Action.Tag == Tag && Action.Pawn.Get() == Actor)
		{
			Action.bOn = false;
		}
	}
}

void FHoldToToggle::Release(FAction& Action)
{
	APawn* Pawn = Action.Pawn.Get();
	const bool bWasOn = Action.bOn;
	Action.bOn = false;
	if (bWasOn && Pawn && Pawn->Implements<UInputReceiverInterface>())
	{
		IInputReceiverInterface::Execute_HandleInput(Pawn, Action.Tag, FInputActionValue(), ETriggerEvent::Completed);
	}
}

void FHoldToToggle::ReleaseAll()
{
	for (FAction& Action : Actions)
	{
		Release(Action);
	}
}

bool FHoldToToggle::HasReasonToEnd(const FAction& Action, const APawn& Pawn)
{
	if (Action.bEndsWhenStill && Pawn.GetVelocity().SizeSquared() < FMath::Square(HoldToTogglePrivate::StillSpeed))
	{
		return true;
	}
	const ACharacter* Character = Action.bEndsWhenStanding ? Cast<ACharacter>(&Pawn) : nullptr;
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	return Movement && Movement->IsMovingOnGround() && !Character->IsCrouched();
}

void FHoldToToggle::Tick(double Now)
{
	for (FAction& Action : Actions)
	{
		if (!Action.bOn)
		{
			continue;
		}
		const APawn* Pawn = Action.Pawn.Get();
		if (!Pawn || !Pawn->GetController())
		{
			Release(Action); // a body left behind
		}
		else if (!HasReasonToEnd(Action, *Pawn))
		{
			Action.IdleSince = 0.0;
		}
		else if (Action.IdleSince <= 0.0)
		{
			Action.IdleSince = Now;
		}
		else if (Now - Action.IdleSince >= HoldToTogglePrivate::IdleSeconds)
		{
			Release(Action);
		}
	}
}

TArray<FString> FHoldToToggle::Describe() const
{
	TArray<FString> Lines;
	for (const FAction& Action : Actions)
	{
		Lines.Add(FString::Printf(TEXT("press once: %s%s"), *Action.Tag.ToString(), Action.bOn ? TEXT(" (on)") : TEXT("")));
	}
	return Lines;
}
