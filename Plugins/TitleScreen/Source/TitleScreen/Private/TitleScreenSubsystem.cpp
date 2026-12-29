#include "TitleScreenSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"
#include "TitleScreenSettings.h"
#include "TitleScreenWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogTitleScreen, Log, All);

namespace TitleScreenPrivate
{
	/** Frames left to the first level to give a local player. */
	constexpr int32 LaunchTries = 300;
}

void UTitleScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	WorldHandle = FWorldDelegates::OnWorldInitializedActors.AddWeakLambda(this, [this](const auto& Params)
	{
		HandleWorldReady(Params.World);
	});
}

void UTitleScreenSubsystem::Deinitialize()
{
	FWorldDelegates::OnWorldInitializedActors.Remove(WorldHandle);
	Widget = nullptr;
	Super::Deinitialize();
}

void UTitleScreenSubsystem::HandleWorldReady(UWorld* World)
{
	if (!World || !World->IsGameWorld() || World->GetGameInstance() != GetGameInstance())
	{
		return;
	}
	if (Widget)
	{
		// The level it covered is gone.
		Widget->RemoveFromParent();
		Widget = nullptr;
	}
	bOpen = false;
	bPausedByUs = false;
	bFreshLevel = false;
	if (bLaunchDone)
	{
		return;
	}
	bLaunchDone = true;
	const UTitleScreenSettings* Settings = GetDefault<UTitleScreenSettings>();
	if (!Settings->bShowOnLaunch || (World->WorldType == EWorldType::PIE && !Settings->bShowInEditor) || World->GetNetMode() != NM_Standalone)
	{
		return;
	}
	bFreshLevel = true;
	bWaitingToShow = true;
	TriesLeft = TitleScreenPrivate::LaunchTries;
	GetGameInstance()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UTitleScreenSubsystem::TryShowAtLaunch));
}

void UTitleScreenSubsystem::TryShowAtLaunch()
{
	if (!bWaitingToShow || Show())
	{
		return;
	}
	if (--TriesLeft > 0)
	{
		GetGameInstance()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UTitleScreenSubsystem::TryShowAtLaunch));
		return;
	}
	UE_LOG(LogTitleScreen, Warning, TEXT("Title screen: no local player, the game starts without it."));
	bWaitingToShow = false;
}

APlayerController* UTitleScreenSubsystem::GetPlayer() const
{
	return GetGameInstance() ? GetGameInstance()->GetFirstLocalPlayerController() : nullptr;
}

bool UTitleScreenSubsystem::Show()
{
	if (bOpen)
	{
		return true;
	}
	APlayerController* Player = GetPlayer();
	if (!Player)
	{
		return false;
	}
	const UTitleScreenSettings* Settings = GetDefault<UTitleScreenSettings>();
	UClass* WidgetClass = Settings->WidgetClass.IsNull() ? nullptr : Settings->WidgetClass.LoadSynchronous();
	Widget = CreateWidget<UTitleScreenWidget>(Player, WidgetClass ? WidgetClass : UTitleScreenWidget::StaticClass());
	if (!Widget)
	{
		bWaitingToShow = false;
		return true; // nothing to wait for: the game starts
	}
	if (!bWaitingToShow)
	{
		bFreshLevel = false; // asked for in the middle of a game
	}
	bWaitingToShow = false;
	bOpen = true;
	Widget->AddToViewport(Settings->ZOrder);

	FInputModeUIOnly InputMode;
	if (UWidget* First = Widget->GetFirstFocus())
	{
		InputMode.SetWidgetToFocus(First->TakeWidget());
	}
	Player->SetInputMode(InputMode);
	Player->SetShowMouseCursor(true);
	bPausedByUs = !UGameplayStatics::IsGamePaused(Player) && UGameplayStatics::SetGamePaused(Player, true);
	return true;
}

void UTitleScreenSubsystem::GiveInputBack() const
{
	if (APlayerController* Player = GetPlayer())
	{
		Player->SetInputMode(FInputModeGameOnly());
		Player->SetShowMouseCursor(false);
	}
}

void UTitleScreenSubsystem::LeaveForNextLevel()
{
	// Still paused and still covered: the abandoned level must not live a last frame.
	GiveInputBack();
	if (Widget)
	{
		Widget->SetIsEnabled(false);
	}
}

void UTitleScreenSubsystem::Close()
{
	bWaitingToShow = false;
	if (!bOpen)
	{
		return;
	}
	bOpen = false;
	if (Widget)
	{
		Widget->RemoveFromParent();
		Widget = nullptr;
	}
	GiveInputBack();
	if (bPausedByUs)
	{
		UGameplayStatics::SetGamePaused(GetPlayer(), false);
		bPausedByUs = false;
	}
}

bool UTitleScreenSubsystem::GetSave(FText& OutDetail) const
{
	FTitleScreenSave Save;
	OnDescribeSave.Broadcast(Save);
	OutDetail = Save.Detail;
	return Save.bAvailable;
}

bool UTitleScreenSubsystem::Continue()
{
	bool bHandled = false;
	OnContinue.Broadcast(bHandled);
	if (bHandled)
	{
		LeaveForNextLevel();
	}
	else
	{
		UE_LOG(LogTitleScreen, Warning, TEXT("Title screen: the saved game could not be opened."));
	}
	return bHandled;
}

void UTitleScreenSubsystem::NewGame()
{
	const FString& Level = GetDefault<UTitleScreenSettings>()->NewGameLevel;
	const bool bSameLevel = Level.IsEmpty() || (GetWorld() && Level == UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName()));
	if (bSameLevel && bFreshLevel)
	{
		Close();
		return;
	}
	bool bHandled = false;
	OnNewGame.Broadcast(Level, bHandled);
	if (!bHandled)
	{
		if (bSameLevel)
		{
			Close();
			return;
		}
		UGameplayStatics::OpenLevel(this, FName(*Level));
	}
	LeaveForNextLevel();
}

void UTitleScreenSubsystem::Quit()
{
	UKismetSystemLibrary::QuitGame(this, GetPlayer(), EQuitPreference::Quit, /*bIgnorePlatformRestrictions*/ false);
}

#if !UE_BUILD_SHIPPING

static UTitleScreenSubsystem* GetTitleForConsole(const UWorld* World)
{
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UTitleScreenSubsystem>() : nullptr;
}

static FAutoConsoleCommandWithWorldAndArgs GTitleShowCmd(
	TEXT("title.show"),
	TEXT("title.show: puts the title screen up now."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UTitleScreenSubsystem* Title = GetTitleForConsole(World))
		{
			Title->Show();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GTitleCloseCmd(
	TEXT("title.close"),
	TEXT("title.close: takes the title screen away and goes on with the current game."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UTitleScreenSubsystem* Title = GetTitleForConsole(World))
		{
			Title->Close();
		}
	}));

#endif
