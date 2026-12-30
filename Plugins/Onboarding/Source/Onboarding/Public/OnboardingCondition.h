#pragma once

#include "CoreMinimal.h"
#include "OnboardingTypes.h"
#include "UObject/Object.h"
#include "OnboardingCondition.generated.h"

/**
 * A state polled a few times per second while it matters (a lesson waiting for its moment, a
 * proof, a beat). Subclass in C++ or Blueprint; bridges add their own (player in the dark...).
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced, CollapseCategories)
class ONBOARDING_API UOnboardingCondition : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Onboarding")
	bool IsMet(const FOnboardingContext& Context) const;

	/** False when this condition can never be met in this build (a plugin it reads is missing). */
	virtual bool IsAvailable() const { return true; }

	/** Bus events whose last time this condition reads (UOnboardingSubsystem::GetLastEventTime): the subsystem keeps, and saves, only those. */
	virtual void GetWatchedEvents(FGameplayTagContainer& OutEvents) const {}
};

/** Some lessons are learned (or one of them, if not bAll). */
UCLASS(meta = (DisplayName = "Lessons Learned"))
class ONBOARDING_API UOnboardingCondition_LessonsLearned : public UOnboardingCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Condition", meta = (Categories = "Onboarding.Lesson"))
	FGameplayTagContainer Lessons;

	UPROPERTY(EditAnywhere, Category = "Condition")
	bool bAll = true;

	virtual bool IsMet_Implementation(const FOnboardingContext& Context) const override;
};

/** The player stands (almost) still: lost, or waiting for something to happen. */
UCLASS(meta = (DisplayName = "Player Standing Still"))
class ONBOARDING_API UOnboardingCondition_PlayerStill : public UOnboardingCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Condition", meta = (ClampMin = "0.0", Units = "cm/s"))
	float MaxSpeed = 20.f;

	virtual bool IsMet_Implementation(const FOnboardingContext& Context) const override;
};

/** The player is within Radius of an anchor (the console, the locker...). */
UCLASS(meta = (DisplayName = "Player Near Anchor"))
class ONBOARDING_API UOnboardingCondition_NearAnchor : public UOnboardingCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Condition", meta = (Categories = "Onboarding.Anchor"))
	FGameplayTag Anchor;

	UPROPERTY(EditAnywhere, Category = "Condition", meta = (ClampMin = "0.0", Units = "cm"))
	float Radius = 300.f;

	/** Also require the player to look roughly at it. */
	UPROPERTY(EditAnywhere, Category = "Condition")
	bool bMustLookAt = false;

	virtual bool IsMet_Implementation(const FOnboardingContext& Context) const override;
};

/**
 * A scenario is running and has not come to this beat yet: in Hold While, it keeps a lesson for later
 * in the opening, whatever happens before. Never met once the scenario is over or skipped.
 */
UCLASS(meta = (DisplayName = "Before Scenario Beat"))
class ONBOARDING_API UOnboardingCondition_BeforeBeat : public UOnboardingCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Condition")
	FName BeatId;

	virtual bool IsMet_Implementation(const FOnboardingContext& Context) const override;
};

/** The opposite of another condition. */
UCLASS(meta = (DisplayName = "Not"))
class ONBOARDING_API UOnboardingCondition_Not : public UOnboardingCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Instanced, Category = "Condition")
	TObjectPtr<UOnboardingCondition> Condition = nullptr;

	virtual bool IsMet_Implementation(const FOnboardingContext& Context) const override;
	virtual bool IsAvailable() const override;
	virtual void GetWatchedEvents(FGameplayTagContainer& OutEvents) const override;
};

/**
 * One of the Since events happened, and none of the Until events after it: away on a mission (left,
 * not back yet), a creature near (arrived, not gone). Saved with the game.
 */
UCLASS(meta = (DisplayName = "Between Events"))
class ONBOARDING_API UOnboardingCondition_BetweenEvents : public UOnboardingCondition
{
	GENERATED_BODY()

public:
	/** Exact bus event tags. */
	UPROPERTY(EditAnywhere, Category = "Condition")
	FGameplayTagContainer Since;

	/** Exact bus event tags. */
	UPROPERTY(EditAnywhere, Category = "Condition")
	FGameplayTagContainer Until;

	/** Stops being true this long after the Since event, even without an Until event (0 = never). */
	UPROPERTY(EditAnywhere, Category = "Condition", meta = (ClampMin = "0.0", Units = "s"))
	float ForSeconds = 0.f;

	virtual bool IsMet_Implementation(const FOnboardingContext& Context) const override;
	virtual bool IsAvailable() const override;
	virtual void GetWatchedEvents(FGameplayTagContainer& OutEvents) const override;
};
