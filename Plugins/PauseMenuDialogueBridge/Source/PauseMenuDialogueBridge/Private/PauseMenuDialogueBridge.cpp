#include "PauseMenuDialogueBridge.h"

#include "Comms/CommsSubtitleSettings.h"
#include "Comms/CommsSubtitleSubsystem.h"
#include "Comms/CommsSubtitleWidget.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "PauseMenuSettings.h"
#include "PauseMenuSubsystem.h"
#include "PauseMenuTypes.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PauseMenuDialogueBridge"

void UPauseMenuDialogueBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UPauseMenuSubsystem* Menu = Collection.InitializeDependency<UPauseMenuSubsystem>();
	Super::Initialize(Collection);
	if (Menu)
	{
		Menu->OnGatherOptions.AddUObject(this, &UPauseMenuDialogueBridge::Gather);
		Menu->OnPageShown.AddUObject(this, &UPauseMenuDialogueBridge::HandlePage);
	}
}

void UPauseMenuDialogueBridge::Deinitialize()
{
	HideExample();
	if (UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(this))
	{
		Menu->OnGatherOptions.RemoveAll(this);
		Menu->OnPageShown.RemoveAll(this);
	}
	Super::Deinitialize();
}

void UPauseMenuDialogueBridge::Gather(FPauseMenuRows& Rows)
{
	if (!GetDefault<UCommsSubtitleSettings>()->bShowSubtitles)
	{
		return; // the game draws its own
	}
	const FName Page = PauseMenuPage::Interface;
	Rows.AddPage(Page, GameText::Get(TEXT("PauseMenu.Page.Interface"), LOCTEXT("PageInterface", "Subtitles and information")), 60);
	Rows.AddHeading(Page, GameText::Get(TEXT("PauseMenu.Subtitles.Heading"), LOCTEXT("Heading", "Subtitles")));

	// Every change writes the preferences, tells the subtitles on screen, and redraws the example.
	const auto Change = [this](TFunction<void(UCommsSubtitlePreferences&)> Edit)
	{
		UCommsSubtitlePreferences* Preferences = GetMutableDefault<UCommsSubtitlePreferences>();
		Edit(*Preferences);
		Preferences->SaveConfig();
		if (UCommsSubtitleSubsystem* Subtitles = UCommsSubtitleSubsystem::Get(this))
		{
			Subtitles->ApplyPreferences();
		}
		ShowExample();
	};
	Rows.AddToggle(Page, TEXT("Subtitles"), GameText::Get(TEXT("PauseMenu.Subtitles"), LOCTEXT("Subtitles", "Show the subtitles")),
		[]() { return GetDefault<UCommsSubtitlePreferences>()->bShow; },
		[Change](bool bValue) { Change([bValue](UCommsSubtitlePreferences& Preferences) { Preferences.bShow = bValue; }); }, true);
	Rows.AddSlider(Page, TEXT("SubtitleSize"), GameText::Get(TEXT("PauseMenu.Subtitles.Size"), LOCTEXT("Size", "Size of the subtitles")), 0.7f, 2.f, 0.1f,
		[]() { return GetDefault<UCommsSubtitlePreferences>()->Scale; },
		[Change](float Value) { Change([Value](UCommsSubtitlePreferences& Preferences) { Preferences.Scale = Value; }); }, 1.f);
	Rows.AddSlider(Page, TEXT("SubtitleBackground"), GameText::Get(TEXT("PauseMenu.Subtitles.Background"), LOCTEXT("Background", "Background of the subtitles")), 0.f, 1.f, 0.1f,
		[]() { return GetDefault<UCommsSubtitlePreferences>()->BackgroundOpacity; },
		[Change](float Value) { Change([Value](UCommsSubtitlePreferences& Preferences) { Preferences.BackgroundOpacity = Value; }); }, 0.f);
}

void UPauseMenuDialogueBridge::HandlePage(FName Page)
{
	if (Page == PauseMenuPage::Interface)
	{
		ShowExample();
	}
	else
	{
		HideExample();
	}
}

void UPauseMenuDialogueBridge::HideExample()
{
	if (Example)
	{
		Example->RemoveFromParent();
		Example = nullptr;
	}
}

void UPauseMenuDialogueBridge::ShowExample()
{
	HideExample();
	const UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(this);
	const UCommsSubtitleSettings* Settings = GetDefault<UCommsSubtitleSettings>();
	APlayerController* Player = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!Menu || !Menu->IsOpen() || !Player || !Settings->bShowSubtitles || !GetDefault<UCommsSubtitlePreferences>()->bShow)
	{
		return;
	}
	// The widget of the game itself: what is chosen is what will be seen.
	UClass* WidgetClass = Settings->WidgetClass.IsNull() ? nullptr : Settings->WidgetClass.LoadSynchronous();
	Example = CreateWidget<UCommsSubtitleWidget>(Player, WidgetClass ? WidgetClass : UCommsSubtitleWidget::StaticClass());
	if (!Example)
	{
		return;
	}
	Example->SetVisibility(ESlateVisibility::HitTestInvisible);
	Example->AddToViewport(GetDefault<UPauseMenuSettings>()->ZOrder + 1);
	FCommsSubtitleLine Line;
	Line.Speaker = GameText::Get(TEXT("PauseMenu.Subtitles.ExampleSpeaker"), LOCTEXT("ExampleSpeaker", "Radio"));
	Line.SpeakerColor = FLinearColor(0.55f, 0.8f, 1.f);
	Line.Text = GameText::Get(TEXT("PauseMenu.Subtitles.Example"), LOCTEXT("Example", "This is how the crew will be written."));
	Example->SetLines({ Line });
}

#undef LOCTEXT_NAMESPACE
