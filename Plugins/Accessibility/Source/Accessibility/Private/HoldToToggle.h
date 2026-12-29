#pragma once

#include "CoreMinimal.h"
#include "AccessibilitySettings.h"
#include "GameplayTagContainer.h"
#include "Interfaces/ForwardedInputFilter.h"

class APawn;

/** Turns "hold the key" into "press once to start, once more to stop", for the actions the player chose. */
class FHoldToToggle : public IForwardedInputFilter
{
public:
	virtual bool FilterInput(UObject& Receiver, const FGameplayTag& Tag, ETriggerEvent& InOutEvent) override;
	virtual void HandleHoldEnded(const AActor* Actor, const FGameplayTag& Tag) override;

	/** The choices changed. */
	void SetActions(const TArray<FAccessibilityHoldAction>& InActions);
	/** Ends what has no reason to go on. */
	void Tick(double Now);
	/** Lets go of everything, as if every key was released. */
	void ReleaseAll();

	TArray<FString> Describe() const;

private:
	struct FAction
	{
		FGameplayTag Tag;
		bool bEndsWhenStill = false;
		bool bEndsWhenStanding = false;

		TWeakObjectPtr<APawn> Pawn;
		bool bOn = false;
		bool bKeyDown = false;
		/** Since when there is a reason to end it. 0 = there is none. */
		double IdleSince = 0.0;
	};

	static void Release(FAction& Action);
	static bool HasReasonToEnd(const FAction& Action, const APawn& Pawn);

	TArray<FAction> Actions;
};
