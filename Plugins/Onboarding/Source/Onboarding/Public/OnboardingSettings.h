#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "OnboardingTypes.h"
#include "OnboardingSettings.generated.h"

class UOnboardingHintWidget;
class UOnboardingScenario;

/** Project Settings > Game > Onboarding. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Onboarding"))
class ONBOARDING_API UOnboardingSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UOnboardingSettings();

	/** Master switch: off = no lesson opens, no scenario starts (proofs are still recorded). */
	UPROPERTY(Config, EditAnywhere, Category = "General")
	bool bEnabled = true;

	/** Until the player picks one (UOnboardingSubsystem::SetHintMode, saved in the user settings). */
	UPROPERTY(Config, EditAnywhere, Category = "General")
	EOnboardingHintMode DefaultHintMode = EOnboardingHintMode::Full;

	/** Multiplies every hint delay (2 = a patient guide, 0.5 = an insistent one). */
	UPROPERTY(Config, EditAnywhere, Category = "General", meta = (ClampMin = "0.1"))
	float HintDelayScale = 1.f;

	/** Two onboarding lines are never closer than this (a step waits). */
	UPROPERTY(Config, EditAnywhere, Category = "General", meta = (ClampMin = "0.0", Units = "s"))
	float MinSecondsBetweenLines = 6.f;

	/** Breathing space: the first hint of a lesson that opened by itself waits this long after a hint of another lesson. Urgent lessons (Ignore Quiet) do not wait. */
	UPROPERTY(Config, EditAnywhere, Category = "General", meta = (ClampMin = "0.0", Units = "s"))
	float MinSecondsBetweenLessons = 0.f;

	/** A struggle never gives two steps closer than this. */
	UPROPERTY(Config, EditAnywhere, Category = "General", meta = (ClampMin = "0.0", Units = "s"))
	float MinSecondsBetweenStruggleSteps = 4.f;

	/** Conditions are checked this often. */
	UPROPERTY(Config, EditAnywhere, Category = "General", meta = (ClampMin = "0.05", Units = "s"))
	float ConditionPollSeconds = 0.25f;

	/** Bus events (by name, any plugin) after which hints hold their breath: nobody explains the flashlight during an attack. */
	UPROPERTY(Config, EditAnywhere, Category = "Quiet")
	TArray<FName> QuietEvents;

	UPROPERTY(Config, EditAnywhere, Category = "Quiet", meta = (ClampMin = "0.0", Units = "s"))
	float QuietSeconds = 8.f;

	/** Started once, the first time a player pawn with an Onboarding Player component appears (new game). */
	UPROPERTY(Config, EditAnywhere, Category = "Scenario")
	TSoftObjectPtr<UOnboardingScenario> FirstPlayScenario;

	/** Only in these maps (short names, e.g. L_TestProcedural1). Empty = any map. */
	UPROPERTY(Config, EditAnywhere, Category = "Scenario")
	TArray<FString> FirstPlayMaps;

	/** Hint widget the Onboarding Player component creates (unless it has its own). */
	UPROPERTY(Config, EditAnywhere, Category = "Display")
	TSoftClassPtr<UOnboardingHintWidget> HintWidgetClass;

	/** Without a widget: hints as on-screen debug text. */
	UPROPERTY(Config, EditAnywhere, Category = "Display")
	bool bDebugScreenHints = true;

	/** Lines no bridge took: subtitles as on-screen debug text. */
	UPROPERTY(Config, EditAnywhere, Category = "Display")
	bool bDebugSubtitles = true;
};
