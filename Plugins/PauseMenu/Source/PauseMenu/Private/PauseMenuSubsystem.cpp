#include "PauseMenuSubsystem.h"

#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Input/PlayerDevice.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "PauseMenuKeys.h"
#include "PauseMenuOptions.h"
#include "PauseMenuSettings.h"
#include "PauseMenuWidget.h"
#include "Text/GameTextSettings.h"
#include "Widgets/SViewport.h"

#define LOCTEXT_NAMESPACE "PauseMenu"

DEFINE_LOG_CATEGORY_STATIC(LogPauseMenu, Log, All);

UPauseMenuSubsystem* UPauseMenuSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UPauseMenuSubsystem>() : nullptr;
}

bool UPauseMenuSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UPauseMenuSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPauseMenuSubsystem, STATGROUP_Tickables);
}

void UPauseMenuSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UPauseMenuSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UPauseMenuOptions* Options = GetOptions())
	{
		Options->ApplyToWorld();
	}
}

void UPauseMenuSubsystem::Deinitialize()
{
	if (Widget)
	{
		Widget->RemoveFromParent();
		PlayerDevice::SetScreenReadsGamepad(Widget, false);
		Widget = nullptr;
		OnPageShown.Broadcast(NAME_None);
	}
	Super::Deinitialize();
}

UPauseMenuOptions* UPauseMenuSubsystem::GetOptions() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UPauseMenuOptions>() : nullptr;
}

APlayerController* UPauseMenuSubsystem::GetPlayer() const
{
	const UWorld* World = GetWorld();
	APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	return Player && Player->IsLocalController() ? Player : nullptr;
}

// ---- Opening, closing ----

void UPauseMenuSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const APlayerController* Player = GetPlayer();
	if (!Player)
	{
		return;
	}
	WatchPlayer(*Player);
	if (Widget)
	{
		return; // the game could not be paused: the widget has the keys
	}
	const UPauseMenuSettings* Settings = GetDefault<UPauseMenuSettings>();
	const auto IsPressed = [Player](const TArray<FKey>& Keys)
	{
		return Keys.ContainsByPredicate([Player](const FKey& Key) { return Key.IsValid() && Player->WasInputKeyJustPressed(Key); });
	};
	if (IsPressed(Settings->PauseKeys) || (GIsEditor && IsPressed(Settings->EditorPauseKeys)))
	{
		Open();
	}
}

void UPauseMenuSubsystem::WatchPlayer(const APlayerController& Player)
{
	APawn* Pawn = Player.GetPawn();
	if (!Pawn || Pawn == LastPawn.Get())
	{
		return;
	}
	LastPawn = Pawn;
	if (UPauseMenuOptions* Options = GetOptions())
	{
		UCameraComponent* Best = nullptr;
		TInlineComponentArray<UCameraComponent*> Cameras(Pawn);
		for (UCameraComponent* Camera : Cameras)
		{
			if (Camera && (!Best || (Camera->IsActive() && !Best->IsActive())))
			{
				Best = Camera;
			}
		}
		Options->ApplyToCamera(Best);
	}
	OnPlayerPawnChanged.Broadcast(Pawn);
}

bool UPauseMenuSubsystem::Open()
{
	return Show(PauseMenuPage::Main);
}

bool UPauseMenuSubsystem::OpenOptions()
{
	return Show(PauseMenuPage::Options);
}

bool UPauseMenuSubsystem::Show(FName RootPage)
{
	APlayerController* Player = GetPlayer();
	if (Widget || !Player)
	{
		return Widget != nullptr;
	}
	const UPauseMenuSettings* Settings = GetDefault<UPauseMenuSettings>();
	UClass* WidgetClass = Settings->WidgetClass.IsNull() ? nullptr : Settings->WidgetClass.LoadSynchronous();
	Widget = CreateWidget<UPauseMenuWidget>(Player, WidgetClass ? WidgetClass : UPauseMenuWidget::StaticClass());
	if (!Widget)
	{
		return false;
	}

	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	bHadCursor = Player->ShouldShowMouseCursor();
	bHadUIOnly = Viewport && Viewport->IgnoreInput();
	PreviousFocus = FSlateApplication::Get().GetKeyboardFocusedWidget();

	Notice = FText::GetEmpty();
	Widget->SetIsFocusable(true);
	Widget->Start(this, RootPage);
	Widget->AddToViewport(Settings->ZOrder);
	PlayerDevice::SetScreenReadsGamepad(Widget, true);

	// Keys held now will be released in the menu: the game must not keep them down.
	Player->FlushPressedKeys();
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(Widget->TakeWidget());
	Player->SetInputMode(InputMode);
	Player->SetShowMouseCursor(true);
	bPausedByUs = !UGameplayStatics::IsGamePaused(Player) && UGameplayStatics::SetGamePaused(Player, true);
	return true;
}

void UPauseMenuSubsystem::GiveInputBack()
{
	APlayerController* Player = GetPlayer();
	if (!Player)
	{
		return;
	}
	const TSharedPtr<SWidget> Focus = PreviousFocus.Pin();
	PreviousFocus.Reset();
	Player->SetShowMouseCursor(bHadCursor);
	if (bHadUIOnly)
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(Focus);
		Player->SetInputMode(InputMode);
	}
	else if (bHadCursor)
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetWidgetToFocus(Focus);
		Player->SetInputMode(InputMode);
	}
	else
	{
		Player->SetInputMode(FInputModeGameOnly());
		// A screen used without the cursor (a terminal) had the keyboard.
		UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
		if (Focus && Viewport && Focus != StaticCastSharedPtr<SWidget>(Viewport->GetGameViewportWidget()))
		{
			FSlateApplication::Get().SetKeyboardFocus(Focus, EFocusCause::SetDirectly);
		}
	}
}

void UPauseMenuSubsystem::Close()
{
	if (!Widget)
	{
		return;
	}
	NotifyPageLeft(Widget->GetPage(), NAME_None);
	Widget->RemoveFromParent();
	PlayerDevice::SetScreenReadsGamepad(Widget, false);
	Widget = nullptr;
	GiveInputBack();
	if (bPausedByUs)
	{
		UGameplayStatics::SetGamePaused(GetPlayer(), false);
		bPausedByUs = false;
	}
	OnPageShown.Broadcast(NAME_None);
}

void UPauseMenuSubsystem::NotifyPageShown(FName Page)
{
	OnPageShown.Broadcast(Page);
}

void UPauseMenuSubsystem::NotifyPageLeft(FName Page, FName Next)
{
	Notice = FText::GetEmpty();
	UPauseMenuOptions* Options = GetOptions();
	if (!Options)
	{
		return;
	}
	if (Page == PauseMenuPage::KeepVideo && Widget && !Widget->IsVideoSettled())
	{
		Options->SettleVideo(false); // left without an answer
	}
	if (Page == PauseMenuPage::Display && Next != PauseMenuPage::KeepVideo)
	{
		Options->ForgetPendingVideo();
	}
	if (Page != PauseMenuPage::Main && Next != PauseMenuPage::KeepVideo)
	{
		Options->Save();
	}
}

// ---- Save, load, quit ----

FPauseMenuSave UPauseMenuSubsystem::DescribeSave() const
{
	FPauseMenuSave Save;
	OnDescribeSave.Broadcast(Save);
	return Save;
}

bool UPauseMenuSubsystem::SaveGame()
{
	bool bDone = false;
	OnSave.Broadcast(bDone);
	Notice = bDone
		? GameText::Get(TEXT("PauseMenu.Save.Done"), LOCTEXT("SaveDone", "Game saved."))
		: GameText::Get(TEXT("PauseMenu.Save.Failed"), LOCTEXT("SaveFailed", "The game could not be saved."));
	return bDone;
}

void UPauseMenuSubsystem::LoadGame()
{
	bool bDone = false;
	OnLoad.Broadcast(bDone);
	if (!bDone)
	{
		Notice = GameText::Get(TEXT("PauseMenu.Load.Failed"), LOCTEXT("LoadFailed", "The saved game could not be opened."));
		return;
	}
	// Still paused and still covered: the abandoned game must not live a last frame. The widget goes with the level.
	bHadCursor = false;
	bHadUIOnly = false;
	PreviousFocus.Reset();
	GiveInputBack();
	if (Widget)
	{
		Widget->SetIsEnabled(false);
	}
}

void UPauseMenuSubsystem::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, GetPlayer(), EQuitPreference::Quit, /*bIgnorePlatformRestrictions*/ false);
}

// ---- Pages ----

void UPauseMenuSubsystem::BuildPage(FName Page, FPauseMenuPageContent& Out)
{
	const FText Back = GameText::Get(TEXT("PauseMenu.Back"), LOCTEXT("Back", "Back"));
	const auto AddRow = [&Out](FName Id, const FText& Label) -> FPauseMenuRow&
	{
		FPauseMenuRow& Row = Out.Rows.AddDefaulted_GetRef();
		Row.Id = Id;
		Row.Label = Label;
		return Row;
	};

	if (Page == PauseMenuPage::Main)
	{
		BuildMain(Out);
	}
	else if (Page == PauseMenuPage::Quit)
	{
		BuildQuit(Out);
	}
	else if (Page == PauseMenuPage::Load)
	{
		Out.Title = GameText::Get(TEXT("PauseMenu.Load"), LOCTEXT("Load", "Load"));
		Out.Text = GameText::Get(TEXT("PauseMenu.Load.Warning"), LOCTEXT("LoadWarning", "What you did since the last save will be lost."));
		AddRow(TEXT("Cancel"), GameText::Get(TEXT("PauseMenu.Cancel"), LOCTEXT("Cancel", "Cancel"))).bGoesBack = true;
		AddRow(TEXT("Load"), GameText::Get(TEXT("PauseMenu.Load.Confirm"), LOCTEXT("LoadConfirm", "Load the saved game"))).Run = [this]() { LoadGame(); };
	}
	else if (Page == PauseMenuPage::KeepVideo)
	{
		Out.Title = GameText::Get(TEXT("PauseMenu.KeepVideo"), LOCTEXT("KeepVideo", "Keep this display?"));
		const auto Settle = [this](bool bKeep)
		{
			return [this, bKeep]()
			{
				if (UPauseMenuOptions* Options = GetOptions())
				{
					Options->SettleVideo(bKeep);
				}
				if (Widget)
				{
					Widget->MarkVideoSettled();
				}
			};
		};
		FPauseMenuRow& Undo = AddRow(TEXT("Revert"), GameText::Get(TEXT("PauseMenu.KeepVideo.Revert"), LOCTEXT("KeepVideoRevert", "Put the old one back")));
		Undo.Run = Settle(false);
		Undo.bGoesBack = true;
		FPauseMenuRow& Keep = AddRow(TEXT("Keep"), GameText::Get(TEXT("PauseMenu.KeepVideo.Keep"), LOCTEXT("KeepVideoKeep", "Keep")));
		Keep.Run = Settle(true);
		Keep.bGoesBack = true;
	}
	else
	{
		BuildOptionPage(Page, Out);
		AddRow(TEXT("Back"), Back).bGoesBack = true;
	}
}

void UPauseMenuSubsystem::BuildMain(FPauseMenuPageContent& Out)
{
	Out.Title = GameText::Get(TEXT("PauseMenu.Title"), LOCTEXT("Title", "Paused"));
	const FPauseMenuSave Save = DescribeSave();
	Out.Text = Save.Detail;

	FPauseMenuRow Row;
	Row.Id = TEXT("Resume");
	Row.Label = GameText::Get(TEXT("PauseMenu.Resume"), LOCTEXT("Resume", "Resume"));
	Row.bGoesBack = true;
	Out.Rows.Add(Row);

	if (Save.bSupported)
	{
		Row = FPauseMenuRow();
		Row.Id = TEXT("Save");
		Row.Label = GameText::Get(TEXT("PauseMenu.Save"), LOCTEXT("Save", "Save"));
		Row.bEnabled = Save.bCanSave;
		Row.Help = Save.bCanSave ? FText::GetEmpty() : GameText::Get(TEXT("PauseMenu.Save.NotNow"), LOCTEXT("SaveNotNow", "Not possible right now."));
		Row.Run = [this]() { SaveGame(); };
		Out.Rows.Add(Row);

		Row = FPauseMenuRow();
		Row.Id = TEXT("Load");
		Row.Label = GameText::Get(TEXT("PauseMenu.Load"), LOCTEXT("Load", "Load"));
		Row.bEnabled = Save.bAvailable;
		Row.OpensPage = PauseMenuPage::Load;
		Out.Rows.Add(Row);
	}

	Row = FPauseMenuRow();
	Row.Id = TEXT("Options");
	Row.Label = GameText::Get(TEXT("PauseMenu.Options"), LOCTEXT("Options", "Options"));
	Row.OpensPage = PauseMenuPage::Options;
	Out.Rows.Add(Row);

	Row = FPauseMenuRow();
	Row.Id = TEXT("Quit");
	Row.Label = GameText::Get(TEXT("PauseMenu.Quit"), LOCTEXT("Quit", "Quit the game"));
	Row.OpensPage = PauseMenuPage::Quit;
	Out.Rows.Add(Row);
}

void UPauseMenuSubsystem::BuildQuit(FPauseMenuPageContent& Out)
{
	Out.Title = GameText::Get(TEXT("PauseMenu.Quit"), LOCTEXT("Quit", "Quit the game"));
	const FPauseMenuSave Save = DescribeSave();
	Out.Text = Save.Detail;

	FPauseMenuRow Row;
	Row.Id = TEXT("Cancel");
	Row.Label = GameText::Get(TEXT("PauseMenu.Cancel"), LOCTEXT("Cancel", "Cancel"));
	Row.bGoesBack = true;
	Out.Rows.Add(Row);

	if (Save.bSupported)
	{
		Row = FPauseMenuRow();
		Row.Id = TEXT("SaveAndQuit");
		Row.Label = GameText::Get(TEXT("PauseMenu.Quit.Save"), LOCTEXT("SaveAndQuit", "Save and quit"));
		Row.bEnabled = Save.bCanSave;
		Row.Help = Save.bCanSave ? FText::GetEmpty() : GameText::Get(TEXT("PauseMenu.Save.NotNow"), LOCTEXT("SaveNotNow", "Not possible right now."));
		Row.Run = [this]()
		{
			if (SaveGame())
			{
				QuitGame();
			}
		};
		Out.Rows.Add(Row);
	}

	Row = FPauseMenuRow();
	Row.Id = TEXT("QuitNow");
	Row.Label = Save.bSupported
		? GameText::Get(TEXT("PauseMenu.Quit.NoSave"), LOCTEXT("QuitNoSave", "Quit without saving"))
		: GameText::Get(TEXT("PauseMenu.Quit"), LOCTEXT("Quit", "Quit the game"));
	Row.Run = [this]() { QuitGame(); };
	Out.Rows.Add(Row);
}

void UPauseMenuSubsystem::BuildOptionPage(FName Page, FPauseMenuPageContent& Out)
{
	FPauseMenuRows All;
	if (UPauseMenuOptions* Options = GetOptions())
	{
		Options->Gather(All);
	}
	OnGatherOptions.Broadcast(All);

	if (Page == PauseMenuPage::Options)
	{
		Out.Title = GameText::Get(TEXT("PauseMenu.Options"), LOCTEXT("Options", "Options"));
		All.Pages.StableSort([](const FPauseMenuPageInfo& A, const FPauseMenuPageInfo& B) { return A.Order < B.Order; });
		for (const FPauseMenuPageInfo& Info : All.Pages)
		{
			FPauseMenuRow& Row = Out.Rows.AddDefaulted_GetRef();
			Row.Id = Info.Id;
			Row.Label = Info.Label;
			Row.OpensPage = Info.Id;
		}
		return;
	}

	const FPauseMenuPageInfo* Info = All.Pages.FindByPredicate([Page](const FPauseMenuPageInfo& Other) { return Other.Id == Page; });
	Out.Title = Info ? Info->Label : FText::FromName(Page);
	TArray<TFunction<void()>> Resets;
	for (const FPauseMenuRow& Row : All.Rows)
	{
		// A link to a page whose plugin is absent leads nowhere.
		const bool bDeadLink = !Row.OpensPage.IsNone() && Row.OpensPage != PauseMenuPage::KeepVideo
			&& !All.Pages.ContainsByPredicate([&Row](const FPauseMenuPageInfo& Other) { return Other.Id == Row.OpensPage; });
		if (Row.Page == Page && !bDeadLink)
		{
			Out.Rows.Add(Row);
			if (Row.Reset)
			{
				Resets.Add(Row.Reset);
			}
		}
	}
	if (Resets.Num() > 0)
	{
		FPauseMenuRow& Row = Out.Rows.AddDefaulted_GetRef();
		Row.Id = TEXT("Reset");
		Row.Label = GameText::Get(TEXT("PauseMenu.Reset"), LOCTEXT("Reset", "Back to the original settings"));
		Row.Run = [Resets]()
		{
			for (const TFunction<void()>& Reset : Resets)
			{
				Reset();
			}
		};
	}
}

#undef LOCTEXT_NAMESPACE

// ---- Console ----

#if !UE_BUILD_SHIPPING

static FAutoConsoleCommandWithWorldAndArgs GMenuOpenCmd(
	TEXT("menu.open"),
	TEXT("menu.open: opens the pause menu."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(World))
		{
			Menu->Open();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GMenuOptionsCmd(
	TEXT("menu.options"),
	TEXT("menu.options: opens the options alone, as a title screen would."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(World))
		{
			Menu->OpenOptions();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GMenuCloseCmd(
	TEXT("menu.close"),
	TEXT("menu.close: closes the menu and resumes the game."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(World))
		{
			Menu->Close();
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GMenuStatusCmd(
	TEXT("menu.status"),
	TEXT("menu.status: the player's options as they are applied."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		const UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(World);
		const UPauseMenuOptions* Options = Menu ? Menu->GetOptions() : nullptr;
		if (!Options)
		{
			return;
		}
		const UPauseMenuPreferences* Preferences = GetDefault<UPauseMenuPreferences>();
		UE_LOG(LogPauseMenu, Display, TEXT("Mouse x%.2f%s, stick x%.2f%s, view %.0f, gamma %.2f, volume %.2f"),
			Preferences->MouseSensitivity, Preferences->bInvertMouse ? TEXT(" inverted") : TEXT(""),
			Preferences->StickSensitivity, Preferences->bInvertStick ? TEXT(" inverted") : TEXT(""),
			Options->GetFieldOfView(), Preferences->Brightness, Preferences->MasterVolume);
		if (Options->GetKeys())
		{
			for (const FPauseMenuKeyRow& Row : Options->GetKeys()->GetRows())
			{
				UE_LOG(LogPauseMenu, Display, TEXT("  %s: %s (was %s)"), *Row.Id, *Row.Current.ToString(), *Row.Default.ToString());
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GMenuResetCmd(
	TEXT("menu.reset"),
	TEXT("menu.reset: every option of every page back to the original."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(World);
		UPauseMenuOptions* Options = Menu ? Menu->GetOptions() : nullptr;
		if (!Options)
		{
			return;
		}
		FPauseMenuRows All;
		Options->Gather(All);
		Menu->OnGatherOptions.Broadcast(All);
		for (const FPauseMenuRow& Row : All.Rows)
		{
			if (Row.Reset)
			{
				Row.Reset();
			}
		}
		Options->Save();
	}));

#endif
