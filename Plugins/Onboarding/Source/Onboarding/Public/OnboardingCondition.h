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
};
