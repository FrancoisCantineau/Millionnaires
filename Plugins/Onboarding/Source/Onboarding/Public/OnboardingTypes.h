#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "OnboardingTypes.generated.h"

class APawn;
class UInputAction;
class UOnboardingAction;
class UOnboardingCondition;
class UOnboardingSubsystem;
class USoundBase;

/** How much help the player gets. A player setting (saved in the user settings), default in Project Settings. */
UENUM(BlueprintType)
enum class EOnboardingHintMode : uint8
{
	/** Voice lines, things blinking in the world, and the last hint steps on screen. */
	Full,
	/** Voice lines and things in the world only: no text on screen. */
	Diegetic,
	/** No hints at all. Lessons are still tracked (scenario beats go on when the player does the thing). */
	Off
};

UENUM(BlueprintType)
enum class EOnboardingLessonStatus : uint8
{
	/** Not being taught (waiting for its moment, or its moment passed). */
	Dormant,
	/** Being taught: hints climb until the player proves it. */
	Open,
	Learned
};

UENUM(BlueprintType)
enum class EOnboardingTriggerKind : uint8
{
	/** An event on the GameplayCore event bus. */
	Event,
	/** The player pressed an input (its tag, as the pawn forwards it to its components). */
	Input,
	/** A condition polled a few times per second (player in the dark, near a console, standing still...). */
	Condition
};

/** One thing that can happen: an event, an input, or a condition that holds long enough. */
USTRUCT(BlueprintType)
struct ONBOARDING_API FOnboardingTrigger
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger")
	EOnboardingTriggerKind Kind = EOnboardingTriggerKind::Event;

	/** Bus event. A tag from a disabled plugin is invalid: the trigger is then ignored. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger", meta = (EditCondition = "Kind == EOnboardingTriggerKind::Event", EditConditionHides))
	FGameplayTag EventTag;

	/** Also match child tags of EventTag (Event.Threat matches Event.Threat.Seen). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger", meta = (EditCondition = "Kind == EOnboardingTriggerKind::Event", EditConditionHides))
	bool bIncludeChildTags = false;

	/** Only events whose AdditionalTags contain all of these (a zone, an area, a lesson...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger", meta = (EditCondition = "Kind == EOnboardingTriggerKind::Event", EditConditionHides))
	FGameplayTagContainer RequiredTags;

	/** Only events with this Name (a caller id, a beat id...). None = any. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger", meta = (EditCondition = "Kind == EOnboardingTriggerKind::Event", EditConditionHides))
	FName RequiredName;

	/** Input tag (Action.Flashlight.Toggle...). Child tags match too. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger", meta = (EditCondition = "Kind == EOnboardingTriggerKind::Input", EditConditionHides))
	FGameplayTag InputTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Trigger", meta = (EditCondition = "Kind == EOnboardingTriggerKind::Condition", EditConditionHides))
	TObjectPtr<UOnboardingCondition> Condition = nullptr;

	/** The condition must hold this long (seconds of play) before it counts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger", meta = (EditCondition = "Kind == EOnboardingTriggerKind::Condition", EditConditionHides, ClampMin = "0.0", Units = "s"))
	float SustainSeconds = 0.f;

	/** Can this trigger ever fire in this build (its tag exists, its condition's plugin is there)? */
	bool IsUsable() const;
};

/** A spoken line. Routed by bridges (ship radio, intercom...); without bridge: played in 2D + OnLineSpoken. */
USTRUCT(BlueprintType)
struct ONBOARDING_API FOnboardingLine
{
	GENERATED_BODY()

	/** Who speaks. Bridges map it to their speakers (e.g. "Meridian" -> the ship AI on the radio). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	FName SpeakerId;

	/** Shown when no bridge knows SpeakerId. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	FText SpeakerName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line", meta = (MultiLine = true))
	FText Text;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	TSoftObjectPtr<USoundBase> Voice;

	/** For the router: higher talks first (radio priorities: 0 chatter, 50 mission, 100 alarm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	int32 Priority = 60;

	bool IsEmpty() const { return Text.IsEmpty() && Voice.IsNull(); }
};

/** What the hint widget shows. */
USTRUCT(BlueprintType)
struct ONBOARDING_API FOnboardingScreenHint
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Hint")
	FGameplayTag LessonTag;

	/** Already formatted: {Key} replaced by the key bound to InputAction. */
	UPROPERTY(BlueprintReadOnly, Category = "Hint")
	FText Text;

	/** For a key icon (InputGlyphCore or your own). May be null. */
	UPROPERTY(BlueprintReadOnly, Category = "Hint")
	TObjectPtr<UInputAction> InputAction = nullptr;
};

/** One rung of the hint ladder. */
USTRUCT(BlueprintType)
struct ONBOARDING_API FOnboardingHintStep
{
	GENERATED_BODY()

	/** Seconds of play after the lesson opened (first step) or after the previous step. Scaled by the hint delay setting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hint", meta = (ClampMin = "0.0", Units = "s"))
	float DelaySeconds = 10.f;

	/** Said when the step comes (none in Off mode). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hint")
	FOnboardingLine Line;

	/** Discreet text on screen (Full mode only). {Key} = the key bound to InputAction. Keep it for the last steps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hint", meta = (MultiLine = true))
	FText ScreenText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hint")
	TSoftObjectPtr<UInputAction> InputAction;

	/** How long the text stays. 0 = until the lesson is learned or closed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hint", meta = (ClampMin = "0.0", Units = "s"))
	float ScreenSeconds = 0.f;

	/** Anchors (UOnboardingAnchorComponent) that blink from this step until the lesson ends: the console to use, the box that rings. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hint", meta = (Categories = "Onboarding.Anchor"))
	FGameplayTagContainer HighlightAnchors;

	/** Anything else (a lamp that sputters, a sound, a map route...). Run in Full and Diegetic modes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Hint")
	TArray<TObjectPtr<UOnboardingAction>> Actions;
};

/** Passed to conditions and actions. */
USTRUCT(BlueprintType)
struct ONBOARDING_API FOnboardingContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Onboarding")
	TObjectPtr<UOnboardingSubsystem> Subsystem = nullptr;

	/** The local player's pawn (the one with an Onboarding Player component). May be null. */
	UPROPERTY(BlueprintReadOnly, Category = "Onboarding")
	TObjectPtr<APawn> Player = nullptr;

	/** The lesson being taught, if any. */
	UPROPERTY(BlueprintReadOnly, Category = "Onboarding")
	FGameplayTag LessonTag;

	/** The scenario beat, if any. */
	UPROPERTY(BlueprintReadOnly, Category = "Onboarding")
	FName BeatId;
};

/** Saved state of one lesson. */
USTRUCT()
struct ONBOARDING_API FOnboardingLessonRecord
{
	GENERATED_BODY()

	UPROPERTY()
	EOnboardingLessonStatus Status = EOnboardingLessonStatus::Dormant;

	UPROPERTY()
	int32 Proofs = 0;

	/** Play seconds of the last proof (-1 = never). */
	UPROPERTY()
	double LastProofAt = -1.0;

	UPROPERTY()
	int32 TimesOpened = 0;

	UPROPERTY()
	int32 HintsGiven = 0;

	UPROPERTY()
	int32 RemindersGiven = 0;

	/** Learned before any hint was given. */
	UPROPERTY()
	bool bLearnedAlone = false;
};

UENUM()
enum class EOnboardingScenarioStatus : uint8
{
	None,
	Running,
	Completed,
	Skipped
};

USTRUCT()
struct ONBOARDING_API FOnboardingSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FGameplayTag, FOnboardingLessonRecord> Lessons;

	/** Scenario running or last run (its asset). */
	UPROPERTY()
	FSoftObjectPath Scenario;

	UPROPERTY()
	EOnboardingScenarioStatus ScenarioStatus = EOnboardingScenarioStatus::None;

	UPROPERTY()
	int32 BeatIndex = 0;

	/** The current beat already ran its start actions: on load, or in another body, it goes on instead of starting over. */
	UPROPERTY()
	bool bBeatBegun = false;

	/** Play seconds when the current beat began. */
	UPROPERTY()
	double BeatStartedAt = 0.0;

	/** What the current beat waits for already happened. */
	UPROPERTY()
	bool bBeatTriggerFired = false;

	/** Play seconds of the last time each watched bus event happened (condition Between Events). */
	UPROPERTY()
	TMap<FGameplayTag, double> EventTimes;

	/** Scenarios finished or skipped (asset paths): never auto-started again. */
	UPROPERTY()
	TArray<FSoftObjectPath> FinishedScenarios;

	/** Seconds of play counted by the subsystem (hint clocks, reminders). */
	UPROPERTY()
	double PlaySeconds = 0.0;
};
