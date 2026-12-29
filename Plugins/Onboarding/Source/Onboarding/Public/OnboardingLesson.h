#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "OnboardingTypes.h"
#include "OnboardingLesson.generated.h"

/**
 * One thing the player must understand (the flashlight, answering the intercom, light freezes the
 * creature...). Found automatically (no list to fill).
 *
 * Life of a lesson:
 *  - Dormant until its moment: one of the Opportunities happens (if bOpensOnOpportunity) and the
 *    Prerequisites are learned; or a scenario beat / an action / Request.Onboarding.Open opens it
 *    (prerequisites still hold: a lesson listed in a beat after another one opens at its own moment).
 *  - Open: the hint ladder climbs, step after step, only while the player does not get it.
 *    A Struggle (hit by the creature, the same locked door twice) gives the next step at once.
 *    A Close trigger (the light came back) puts it back to sleep until the next moment.
 *  - Learned as soon as the Proofs are seen RequiredProofs times. Proofs count even before the
 *    lesson opens (bCountProofsBeforeOpening): a player who finds it alone never hears it.
 *  - Long after, if the player has not done it for ReminderAfterSeconds and the moment comes
 *    again, one Reminder step is given (MaxReminders times).
 */
UCLASS(BlueprintType)
class ONBOARDING_API UOnboardingLesson : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Identity (Onboarding.Lesson.*, declared in the game's tag table). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lesson", meta = (Categories = "Onboarding.Lesson"))
	FGameplayTag LessonTag;

	/** For logs and a "what I know" page. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lesson")
	FText Title;

	/** What to remember, for a "what I know" page (UOnboardingSubsystem::GetGuideLessons). Empty = not on that page. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lesson", meta = (MultiLine = true))
	FText Summary;

	/** The key named by {Key} in Summary. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lesson")
	TSoftObjectPtr<UInputAction> SummaryAction;

	/** Place on the "what I know" page (low first). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lesson")
	int32 GuideOrder = 0;

	/** When two lessons are open, the higher one owns the screen hint and talks first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lesson")
	int32 Priority = 0;

	/** Taught only once these are learned. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lesson", meta = (Categories = "Onboarding.Lesson"))
	FGameplayTagContainer Prerequisites;

	// --- When ---

	/** Open by itself when an Opportunity happens. Off = only a beat, an action or a request opens it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	bool bOpensOnOpportunity = true;

	/** The right moment to teach it (any of them). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	TArray<FOnboardingTrigger> Opportunities;

	/** The moment passed (any of them): back to dormant, hints stop. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	TArray<FOnboardingTrigger> CloseWhen;

	/**
	 * The wrong moment, as long as any of these is met (away from home, the creature that hates the
	 * lamp is near): the lesson does not open by itself, and once open its hints wait, unseen.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "When")
	TArray<TObjectPtr<UOnboardingCondition>> HoldWhile;

	/** An opportunity event that comes while the lesson is held still counts for this long. 0 = lost. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When", meta = (ClampMin = "0.0", Units = "s"))
	float OpportunityLastsSeconds = 0.f;

	/** Signs the player is stuck (any of them): next hint step now. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	TArray<FOnboardingTrigger> Struggles;

	/** Do not wait for quiet (hints are held a few seconds after a scare or an attack, see settings). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	bool bIgnoreQuiet = false;

	// --- Proof ---

	/** What shows the player got it (any of them). No usable proof (plugin missing) = the lesson is skipped. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Proof")
	TArray<FOnboardingTrigger> Proofs;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Proof", meta = (ClampMin = "1"))
	int32 RequiredProofs = 1;

	/** Proofs seen while dormant count (the player found it alone: no hint ever). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Proof")
	bool bCountProofsBeforeOpening = true;

	// --- Hints ---

	/** The ladder, gentlest first: a voice line, then something blinking, a discreet text last. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hints")
	TArray<FOnboardingHintStep> Hints;

	/** After the last step, give it again every N seconds (0 = never). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hints", meta = (ClampMin = "0.0", Units = "s"))
	float RepeatLastStepSeconds = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hints", meta = (ClampMin = "0"))
	int32 MaxRepeats = 1;

	/** Said once it is learned ("Good. Keep it on."). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hints")
	FOnboardingLine Acknowledge;

	/** Say Acknowledge only if at least one hint was given (no "well done" to a player who knew). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hints")
	bool bAcknowledgeOnlyAfterHint = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Hints")
	TArray<TObjectPtr<UOnboardingAction>> OnOpened;

	/** Run every time it is learned, hints or not (a door opens, the next beat's setup...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Hints")
	TArray<TObjectPtr<UOnboardingAction>> OnLearned;

	// --- Reminder ---

	/** Seconds of play without a proof before the moment gives a reminder. 0 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reminder", meta = (ClampMin = "0.0", Units = "s"))
	float ReminderAfterSeconds = 0.f;

	/** Given at once when the moment comes again (its DelaySeconds is ignored). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reminder")
	FOnboardingHintStep Reminder;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reminder", meta = (ClampMin = "0"))
	int32 MaxReminders = 1;

	/** At least one proof can fire in this build. */
	bool IsTeachable() const;

};
