#pragma once

#include "CoreMinimal.h"
#include "OnboardingTypes.h"
#include "UObject/Object.h"
#include "OnboardingAction.generated.h"

/**
 * Something done when a hint step comes, a lesson opens or is learned, a beat starts or ends.
 * Subclass in C++ or Blueprint; bridges add their own (an intercom call, a route on the map...).
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced, CollapseCategories)
class ONBOARDING_API UOnboardingAction : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Onboarding")
	void Execute(const FOnboardingContext& Context) const;

	/** Also run when the scenario is skipped, so the world ends up as if the beat was played (a door unlocked, a mission given). */
	UPROPERTY(EditAnywhere, Category = "Action")
	bool bRunWhenSkipped = false;

	/** In a beat's On Started: also run when the beat goes on after a load, or in another body (a call that must ring again). Lines and world changes stay off, they already happened. */
	UPROPERTY(EditAnywhere, Category = "Action")
	bool bRunWhenResumed = false;
};

/** Says a line (voice + subtitle). */
UCLASS(meta = (DisplayName = "Say Line"))
class ONBOARDING_API UOnboardingAction_Say : public UOnboardingAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Action")
	FOnboardingLine Line;

	virtual void Execute_Implementation(const FOnboardingContext& Context) const override;
};

/** Publishes an event on the bus (an orchestrator event or a level script does the rest). */
UCLASS(meta = (DisplayName = "Publish Event"))
class ONBOARDING_API UOnboardingAction_PublishEvent : public UOnboardingAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Action")
	FGameplayTag EventTag;

	UPROPERTY(EditAnywhere, Category = "Action")
	FGameplayTagContainer AdditionalTags;

	UPROPERTY(EditAnywhere, Category = "Action")
	FName Name;

	UPROPERTY(EditAnywhere, Category = "Action")
	float Magnitude = 0.f;

	virtual void Execute_Implementation(const FOnboardingContext& Context) const override;
};

/** Opens lessons now (they teach even if their own moment has not come). */
UCLASS(meta = (DisplayName = "Open Lessons"))
class ONBOARDING_API UOnboardingAction_OpenLessons : public UOnboardingAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Action", meta = (Categories = "Onboarding.Lesson"))
	FGameplayTagContainer Lessons;

	virtual void Execute_Implementation(const FOnboardingContext& Context) const override;
};

/** Marks lessons as learned (the game showed it in a cutscene, or it no longer matters). */
UCLASS(meta = (DisplayName = "Learn Lessons"))
class ONBOARDING_API UOnboardingAction_LearnLessons : public UOnboardingAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Action", meta = (Categories = "Onboarding.Lesson"))
	FGameplayTagContainer Lessons;

	virtual void Execute_Implementation(const FOnboardingContext& Context) const override;
};

/** Makes anchors blink (or stop). Use it in beats; hint steps have their own HighlightAnchors. */
UCLASS(meta = (DisplayName = "Highlight Anchors"))
class ONBOARDING_API UOnboardingAction_Highlight : public UOnboardingAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Action", meta = (Categories = "Onboarding.Anchor"))
	FGameplayTagContainer Anchors;

	UPROPERTY(EditAnywhere, Category = "Action")
	bool bOn = true;

	virtual void Execute_Implementation(const FOnboardingContext& Context) const override;
};

/** Plays a sound in 2D (a chime, a distant bang that makes the player look). */
UCLASS(meta = (DisplayName = "Play Sound 2D"))
class ONBOARDING_API UOnboardingAction_PlaySound : public UOnboardingAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Action")
	TSoftObjectPtr<USoundBase> Sound;

	UPROPERTY(EditAnywhere, Category = "Action", meta = (ClampMin = "0.0"))
	float Volume = 1.f;

	virtual void Execute_Implementation(const FOnboardingContext& Context) const override;
};
