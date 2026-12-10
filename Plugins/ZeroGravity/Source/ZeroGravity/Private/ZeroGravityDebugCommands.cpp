// Console commands to test zero gravity without incidents or scripts.
//   gravity.set Zone.Quarter.Deck2 off      (or unstable / normal; "all" = every volume)
//   gravity.clear [Zone tag | all]          (removes the console's requests)
//   gravity.list                            (volumes, their state and gravity scale)

#include "ZeroGravityModule.h"
#include "ZeroGravitySubsystem.h"
#include "ZeroGravityVolume.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

namespace ZeroGravityDebug
{
	static const FName ConsoleSource(TEXT("Console"));

	static void Print(const FString& Message)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Cyan, Message);
		}
		UE_LOG(LogZeroGravity, Log, TEXT("[Gravity] %s"), *Message);
	}

	/** "all" or empty = whole world; else a gameplay tag. False if the tag does not exist. */
	static bool ParseArea(const FString& Text, FGameplayTag& OutArea)
	{
		OutArea = FGameplayTag();
		if (Text.IsEmpty() || Text.Equals(TEXT("all"), ESearchCase::IgnoreCase))
		{
			return true;
		}
		OutArea = FGameplayTag::RequestGameplayTag(FName(*Text), false);
		return OutArea.IsValid();
	}

	static bool ParseState(const FString& Text, EZeroGravityState& OutState)
	{
		if (Text.Equals(TEXT("off"), ESearchCase::IgnoreCase) || Text.Equals(TEXT("0")))
		{
			OutState = EZeroGravityState::Off;
			return true;
		}
		if (Text.Equals(TEXT("unstable"), ESearchCase::IgnoreCase))
		{
			OutState = EZeroGravityState::Unstable;
			return true;
		}
		if (Text.Equals(TEXT("normal"), ESearchCase::IgnoreCase) || Text.Equals(TEXT("on"), ESearchCase::IgnoreCase) || Text.Equals(TEXT("1")))
		{
			OutState = EZeroGravityState::Normal;
			return true;
		}
		return false;
	}
}

static FAutoConsoleCommandWithWorldAndArgs GGravitySetCmd(
	TEXT("gravity.set"),
	TEXT("gravity.set <Area tag | all> <off | unstable | normal>: sets the gravity of the volumes of that area."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UZeroGravitySubsystem* Gravity = World ? World->GetSubsystem<UZeroGravitySubsystem>() : nullptr;
		FGameplayTag Area;
		EZeroGravityState State = EZeroGravityState::Off;
		if (!Gravity || Args.Num() < 2 || !ZeroGravityDebug::ParseState(Args[1], State))
		{
			ZeroGravityDebug::Print(TEXT("Usage: gravity.set <Area tag | all> <off | unstable | normal>"));
			return;
		}
		if (!ZeroGravityDebug::ParseArea(Args[0], Area))
		{
			ZeroGravityDebug::Print(FString::Printf(TEXT("Unknown tag %s"), *Args[0]));
			return;
		}
		Gravity->SetAreaState(Area, State, ZeroGravityDebug::ConsoleSource);
		ZeroGravityDebug::Print(FString::Printf(TEXT("%s: %s (%d volume(s))"),
			Area.IsValid() ? *Area.ToString() : TEXT("all"), *UEnum::GetValueAsString(State), Gravity->GetVolumes(Area).Num()));
	}));

static FAutoConsoleCommandWithWorldAndArgs GGravityClearCmd(
	TEXT("gravity.clear"),
	TEXT("gravity.clear [Area tag | all]: removes what gravity.set asked (volumes go back to their other states)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UZeroGravitySubsystem* Gravity = World ? World->GetSubsystem<UZeroGravitySubsystem>() : nullptr;
		if (!Gravity)
		{
			return;
		}
		if (Args.Num() == 0 || Args[0].Equals(TEXT("all"), ESearchCase::IgnoreCase))
		{
			Gravity->ClearSource(ZeroGravityDebug::ConsoleSource);
			ZeroGravityDebug::Print(TEXT("Console gravity requests cleared."));
			return;
		}
		FGameplayTag Area;
		if (!ZeroGravityDebug::ParseArea(Args[0], Area))
		{
			ZeroGravityDebug::Print(FString::Printf(TEXT("Unknown tag %s"), *Args[0]));
			return;
		}
		Gravity->ClearAreaState(Area, ZeroGravityDebug::ConsoleSource);
		ZeroGravityDebug::Print(FString::Printf(TEXT("Console request on %s cleared."), *Area.ToString()));
	}));

static FAutoConsoleCommandWithWorldAndArgs GGravityListCmd(
	TEXT("gravity.list"),
	TEXT("gravity.list: zero gravity volumes, their state and gravity scale, and the requests."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UZeroGravitySubsystem* Gravity = World ? World->GetSubsystem<UZeroGravitySubsystem>() : nullptr;
		if (!Gravity)
		{
			return;
		}
		const TArray<AZeroGravityVolume*> Volumes = Gravity->GetVolumes(FGameplayTag());
		ZeroGravityDebug::Print(FString::Printf(TEXT("%d volume(s), %d request(s)"), Volumes.Num(), Gravity->GetRequests().Num()));
		for (const AZeroGravityVolume* Volume : Volumes)
		{
			ZeroGravityDebug::Print(FString::Printf(TEXT("  %s [%s] %s scale %.2f%s"), *Volume->GetName(), *Volume->AreaTag.ToString(),
				*UEnum::GetValueAsString(Volume->GetState()), Volume->GetGravityScale(), Volume->IsWeightless() ? TEXT(" WEIGHTLESS") : TEXT("")));
		}
		for (const FZeroGravityAreaRequest& Request : Gravity->GetRequests())
		{
			ZeroGravityDebug::Print(FString::Printf(TEXT("  request %s on %s by %s"), *UEnum::GetValueAsString(Request.State),
				Request.Area.IsValid() ? *Request.Area.ToString() : TEXT("all"), *Request.Source.ToString()));
		}
	}));

#endif
