#include "Engine/World.h"
#include "GamepadSubsystem.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

DEFINE_LOG_CATEGORY_STATIC(LogGamepadSupport, Log, All);

static FAutoConsoleCommandWithWorldAndArgs GPadStatusCmd(
	TEXT("pad.status"),
	TEXT("pad.status: the device in hand and what each button does."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (const UGamepadSubsystem* Gamepad = UGamepadSubsystem::Get(World))
		{
			for (const FString& Line : Gamepad->Describe())
			{
				UE_LOG(LogGamepadSupport, Display, TEXT("%s"), *Line);
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GPadStyleCmd(
	TEXT("pad.style"),
	TEXT("pad.style xbox|ps: names and icons of the buttons."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UGamepadSubsystem* Gamepad = UGamepadSubsystem::Get(World);
		if (Gamepad && Args.Num() > 0)
		{
			Gamepad->SetButtonStyle(Args[0].StartsWith(TEXT("p")) ? EGamepadButtonStyle::PlayStation : EGamepadButtonStyle::Xbox);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GPadVibrateCmd(
	TEXT("pad.vibrate"),
	TEXT("pad.vibrate [strength]: half a second."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UGamepadSubsystem* Gamepad = UGamepadSubsystem::Get(World))
		{
			Gamepad->SetUsingGamepad(true);
			Gamepad->Vibrate(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.5f, 0.5f, true);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GPadUseCmd(
	TEXT("pad.use"),
	TEXT("pad.use 0/1: as if the player took the keyboard, or the gamepad (until the next key)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UGamepadSubsystem* Gamepad = UGamepadSubsystem::Get(World))
		{
			Gamepad->SetUsingGamepad(Args.IsEmpty() || FCString::Atoi(*Args[0]) != 0);
		}
	}));

#endif
