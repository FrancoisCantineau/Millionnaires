#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "PlayerHUDSubsystem.h"

#if !UE_BUILD_SHIPPING

DEFINE_LOG_CATEGORY_STATIC(LogPlayerHUD, Log, All);

namespace PlayerHUDDebug
{
	static void Print(const FString& Message)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 6.f, FColor::Cyan, Message);
		}
		UE_LOG(LogPlayerHUD, Log, TEXT("[HUD] %s"), *Message);
	}

	static bool IsOn(const FString& Word)
	{
		return Word != TEXT("0") && !Word.Equals(TEXT("off"), ESearchCase::IgnoreCase);
	}
}

static FAutoConsoleCommandWithWorldAndArgs GHUDStatusCmd(
	TEXT("hud.status"),
	TEXT("hud.status: what the HUD shows, who feeds it, and why it is hidden."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (const UPlayerHUDSubsystem* HUD = UPlayerHUDSubsystem::Get(World))
		{
			for (const FString& Line : HUD->Describe())
			{
				PlayerHUDDebug::Print(Line);
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GHUDShowCmd(
	TEXT("hud.show"),
	TEXT("hud.show 0|1: the whole HUD (kept for the next games)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UPlayerHUDSubsystem* HUD = UPlayerHUDSubsystem::Get(World))
		{
			HUD->SetHUDShown(Args.Num() > 0 ? PlayerHUDDebug::IsOn(Args[0]) : !HUD->IsHUDShown());
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GHUDElementCmd(
	TEXT("hud.element"),
	TEXT("hud.element <Health|Hunger|Flashlight|Weapon|Objective|Prompt|Notices|Radio|Hurt> <auto|always|never>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UPlayerHUDSubsystem* HUD = UPlayerHUDSubsystem::Get(World);
		if (!HUD || Args.Num() < 2)
		{
			PlayerHUDDebug::Print(TEXT("hud.element <element> <auto|always|never>"));
			return;
		}
		const EHUDVisibility Mode = Args[1].Equals(TEXT("always"), ESearchCase::IgnoreCase) ? EHUDVisibility::Always
			: (Args[1].Equals(TEXT("never"), ESearchCase::IgnoreCase) ? EHUDVisibility::Never : EHUDVisibility::Auto);
		HUD->SetElementMode(FName(*Args[0]), Mode);
	}));

static FAutoConsoleCommandWithWorldAndArgs GHUDScaleCmd(
	TEXT("hud.scale"),
	TEXT("hud.scale <0.7..2>: size of the HUD."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UPlayerHUDSubsystem* HUD = UPlayerHUDSubsystem::Get(World);
		if (HUD && Args.Num() > 0)
		{
			HUD->SetHUDScale(FCString::Atof(*Args[0]));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GHUDOpacityCmd(
	TEXT("hud.opacity"),
	TEXT("hud.opacity <0.2..1>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UPlayerHUDSubsystem* HUD = UPlayerHUDSubsystem::Get(World);
		if (HUD && Args.Num() > 0)
		{
			HUD->SetHUDOpacity(FCString::Atof(*Args[0]));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GHUDPlatesCmd(
	TEXT("hud.plates"),
	TEXT("hud.plates 0|1: dark plates behind the texts."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UPlayerHUDSubsystem* HUD = UPlayerHUDSubsystem::Get(World))
		{
			HUD->SetTextBackground(Args.Num() == 0 || PlayerHUDDebug::IsOn(Args[0]));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GHUDResetCmd(
	TEXT("hud.reset"),
	TEXT("hud.reset: forgets the player's choices."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UPlayerHUDSubsystem* HUD = UPlayerHUDSubsystem::Get(World))
		{
			HUD->ResetPreferences();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GHUDDemoCmd(
	TEXT("hud.demo"),
	TEXT("hud.demo: test values instead of the real ones, to judge the layout. Again to stop."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UPlayerHUDSubsystem* HUD = UPlayerHUDSubsystem::Get(World))
		{
			HUD->SetDemo(!HUD->IsDemo());
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GHUDHurtCmd(
	TEXT("hud.hurt"),
	TEXT("hud.hurt <0..1>: the edges of the screen after losing that share of the health."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UPlayerHUDSubsystem* HUD = UPlayerHUDSubsystem::Get(World))
		{
			HUD->NotifyHurt(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.2f);
		}
	}));

#endif
