#include "AccessibilitySubsystem.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "SoundCueSubsystem.h"

#if !UE_BUILD_SHIPPING

DEFINE_LOG_CATEGORY_STATIC(LogAccessibility, Log, All);

static FAutoConsoleCommandWithWorldAndArgs GAccessibilityStatusCmd(
	TEXT("access.status"),
	TEXT("access.status: the accessibility options in use."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (const UAccessibilitySubsystem* Accessibility = UAccessibilitySubsystem::Get(World))
		{
			for (const FString& Line : Accessibility->Describe())
			{
				UE_LOG(LogAccessibility, Display, TEXT("%s"), *Line);
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GAccessibilityCueCmd(
	TEXT("access.cue"),
	TEXT("access.cue <cue or sound>: writes it on screen, somewhere around the player (the option must be on)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		USoundCueSubsystem* Cues = USoundCueSubsystem::Get(World);
		if (Cues && (Args.IsEmpty() || !Cues->Try(FName(*Args[0]))))
		{
			for (const FSoundCueRule& Rule : GetDefault<UAccessibilitySettings>()->SoundCues)
			{
				UE_LOG(LogAccessibility, Display, TEXT("%s (%s%s)"), *Rule.Cue.ToString(), *Rule.Sound.ToString(), *Rule.Event.ToString());
			}
		}
	}));

#endif
