#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "OnboardingTypes.h"
#include "OnboardingScenario.generated.h"

/** One beat of a scenario: open some lessons, wait until they are learned (and/or something happens), move on. */
USTRUCT(BlueprintType)
struct ONBOARDING_API FOnboardingBeat
{
	GENERATED_BODY()

	/** Published with Event.Onboarding.Beat.Started / Completed (Name): level scripts hook on it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Beat")
	FName BeatId;

	/** For logs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Beat")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Beat")
	TArray<TObjectPtr<UOnboardingAction>> OnStarted;

	/** Opened when the beat starts (already learned ones are not taught again). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Beat", meta = (Categories = "Onboarding.Lesson"))
	FGameplayTagContainer Lessons;

	/** The beat waits for all Lessons (learned, or impossible in this build) ... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Beat")
	bool bWaitForLessons = true;

	/** ... and, if any, for one of these. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Beat")
	TArray<FOnboardingTrigger> CompleteWhen;

	/** The beat lasts at least this long (a line has time to be said). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Beat", meta = (ClampMin = "0.0", Units = "s"))
	float MinSeconds = 0.f;

	/** Give up waiting after this long (0 = never): the scenario must never block the game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Beat", meta = (ClampMin = "0.0", Units = "s"))
	float MaxSeconds = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Beat")
	TArray<TObjectPtr<UOnboardingAction>> OnCompleted;

	/** Pause before the next beat starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Beat", meta = (ClampMin = "0.0", Units = "s"))
	float DelayAfter = 0.f;
};

/**
 * The opening of a game, beat after beat (wake-up, the console, the first call, the first mission...).
 * Started on the first play (Project Settings > Onboarding), by Request.Onboarding.StartScenario
 * (Name = ScenarioId) or the console. Saved where it is; on load the current beat goes on: its
 * clock keeps its time, its lessons open again, only the actions marked Run When Resumed run again.
 * Skipping runs the actions marked Run When Skipped of every remaining beat.
 */
UCLASS(BlueprintType)
class ONBOARDING_API UOnboardingScenario : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario")
	FName ScenarioId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenario", meta = (TitleProperty = "BeatId"))
	TArray<FOnboardingBeat> Beats;

};
