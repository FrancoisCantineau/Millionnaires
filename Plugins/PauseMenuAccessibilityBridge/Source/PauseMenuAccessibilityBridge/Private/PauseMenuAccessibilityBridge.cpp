#include "PauseMenuAccessibilityBridge.h"

#include "AccessibilitySettings.h"
#include "AccessibilitySubsystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "PauseMenuSettings.h"
#include "PauseMenuSubsystem.h"
#include "PauseMenuTypes.h"
#include "SoundCueSubsystem.h"
#include "SoundCueWidget.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PauseMenuAccessibilityBridge"

void UPauseMenuAccessibilityBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UPauseMenuSubsystem* Menu = Collection.InitializeDependency<UPauseMenuSubsystem>();
	Super::Initialize(Collection);
	if (Menu)
	{
		Menu->OnGatherOptions.AddUObject(this, &UPauseMenuAccessibilityBridge::Gather);
		Menu->OnPageShown.AddUObject(this, &UPauseMenuAccessibilityBridge::HandlePage);
	}
}

void UPauseMenuAccessibilityBridge::Deinitialize()
{
	HideExample();
	if (UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(this))
	{
		Menu->OnGatherOptions.RemoveAll(this);
		Menu->OnPageShown.RemoveAll(this);
	}
	Super::Deinitialize();
}

void UPauseMenuAccessibilityBridge::Gather(FPauseMenuRows& Rows)
{
	UAccessibilitySubsystem* Accessibility = UAccessibilitySubsystem::Get(this);
	if (!Accessibility)
	{
		return;
	}
	const FName Page = PauseMenuPage::Accessibility;
	const auto Preferences = []() { return GetDefault<UAccessibilityPreferences>(); };
	// First: whoever needs it must find it without reading the rest.
	Rows.AddPage(Page, GameText::Get(TEXT("PauseMenu.Page.Accessibility"), LOCTEXT("Page", "Accessibility")), 5);

	Rows.AddHeading(Page, GameText::Get(TEXT("PauseMenu.Access.Vision"), LOCTEXT("Vision", "Seeing")));
	Rows.AddChoice(Page, TEXT("ColorVision"), GameText::Get(TEXT("PauseMenu.Access.Colors"), LOCTEXT("Colors", "Correct the colors")),
		{
			GameText::Get(TEXT("PauseMenu.Access.Colors.Normal"), LOCTEXT("ColorsNormal", "No")),
			GameText::Get(TEXT("PauseMenu.Access.Colors.Green"), LOCTEXT("ColorsGreen", "Trouble with green")),
			GameText::Get(TEXT("PauseMenu.Access.Colors.Red"), LOCTEXT("ColorsRed", "Trouble with red")),
			GameText::Get(TEXT("PauseMenu.Access.Colors.Blue"), LOCTEXT("ColorsBlue", "Trouble with blue"))
		},
		[Preferences]() { return static_cast<int32>(Preferences()->ColorVision); },
		[Accessibility, Preferences](int32 Value)
		{
			Accessibility->SetColorVision(static_cast<EAccessibilityColorVision>(FMath::Clamp(Value, 0, 3)), Preferences()->ColorStrength);
		}, 0)
		.Help = GameText::Get(TEXT("PauseMenu.Access.Colors.Help"), LOCTEXT("ColorsHelp", "Deuteranopia (green), protanopia (red) or tritanopia (blue). Moves apart the colors that look alike."));
	Rows.AddSlider(Page, TEXT("ColorStrength"), GameText::Get(TEXT("PauseMenu.Access.Colors.Strength"), LOCTEXT("ColorsStrength", "Strength of the correction")), 0.1f, 1.f, 0.1f,
		[Preferences]() { return Preferences()->ColorStrength; },
		[Accessibility, Preferences](float Value) { Accessibility->SetColorVision(Preferences()->ColorVision, Value); }, 1.f)
		.bEnabled = Preferences()->ColorVision != EAccessibilityColorVision::Normal;
	Rows.AddToggle(Page, TEXT("ReduceFlashes"), GameText::Get(TEXT("PauseMenu.Access.Flashes"), LOCTEXT("Flashes", "Reduce the flashes")),
		[Preferences]() { return Preferences()->bReduceFlashes; }, [Accessibility](bool bValue) { Accessibility->SetReduceFlashes(bValue); }, false)
		.Help = GameText::Get(TEXT("PauseMenu.Access.Flashes.Help"), LOCTEXT("FlashesHelp", "Softens failing lamps, lightning, beacons and blinking lights. Some flashes may remain."));

	Rows.AddHeading(Page, GameText::Get(TEXT("PauseMenu.Access.Movement"), LOCTEXT("Movement", "Movement on screen")));
	Rows.AddSlider(Page, TEXT("CameraShake"), GameText::Get(TEXT("PauseMenu.Access.Shake"), LOCTEXT("Shake", "Camera shake")), 0.f, 1.f, 0.1f,
		[Preferences]() { return Preferences()->CameraShake; }, [Accessibility](float Value) { Accessibility->SetCameraShake(Value); }, 1.f)
		.Help = GameText::Get(TEXT("PauseMenu.Access.Shake.Help"), LOCTEXT("ShakeHelp", "Impacts and jolts. The sway while walking is on the Display page."));

	Rows.AddHeading(Page, GameText::Get(TEXT("PauseMenu.Access.Hearing"), LOCTEXT("Hearing", "Hearing")));
	Rows.AddChoice(Page, TEXT("SoundCues"), GameText::Get(TEXT("PauseMenu.Access.Cues"), LOCTEXT("Cues", "Write the sounds on screen")),
		{
			GameText::Get(TEXT("PauseMenu.Access.Cues.Off"), LOCTEXT("CuesOff", "No")),
			GameText::Get(TEXT("PauseMenu.Access.Cues.Important"), LOCTEXT("CuesImportant", "Dangers and alerts")),
			GameText::Get(TEXT("PauseMenu.Access.Cues.All"), LOCTEXT("CuesAll", "All"))
		},
		[Preferences]() { return static_cast<int32>(Preferences()->SoundCues); },
		[this, Accessibility](int32 Value)
		{
			Accessibility->SetSoundCues(static_cast<ESoundCueMode>(FMath::Clamp(Value, 0, 2)));
			ShowExample();
		}, 0)
		.Help = GameText::Get(TEXT("PauseMenu.Access.Cues.Help"), LOCTEXT("CuesHelp", "What makes a noise, with an arrow. Up: straight ahead. Down: behind you."));
	Rows.AddSlider(Page, TEXT("SoundCueSize"), GameText::Get(TEXT("PauseMenu.Access.Cues.Size"), LOCTEXT("CuesSize", "Size of these words")), 0.7f, 2.f, 0.1f,
		[Preferences]() { return Preferences()->SoundCueSize; },
		[this, Accessibility](float Value)
		{
			Accessibility->SetSoundCueSize(Value);
			ShowExample();
		}, 1.f)
		.bEnabled = Preferences()->SoundCues != ESoundCueMode::Off;
	Rows.AddAction(Page, TEXT("Subtitles"), GameText::Get(TEXT("PauseMenu.Access.Subtitles"), LOCTEXT("Subtitles", "Subtitles and size of the information")), nullptr)
		.OpensPage = PauseMenuPage::Interface;

	const TArray<FName> Actions = Accessibility->GetHoldActions();
	if (Actions.IsEmpty())
	{
		return;
	}
	Rows.AddHeading(Page, GameText::Get(TEXT("PauseMenu.Access.Hold"), LOCTEXT("Hold", "Hold the key, or press once")));
	const TArray<FText> Choices = {
		GameText::Get(TEXT("PauseMenu.Access.Hold.Hold"), LOCTEXT("HoldHold", "Hold")),
		GameText::Get(TEXT("PauseMenu.Access.Hold.Once"), LOCTEXT("HoldOnce", "Press once"))
	};
	const FText Help = GameText::Get(TEXT("PauseMenu.Access.Hold.Help"), LOCTEXT("HoldHelp", "Press once: a first press starts, a second one stops."));
	for (const FName Action : Actions)
	{
		Rows.AddChoice(Page, Action, UAccessibilitySubsystem::GetActionName(Action), Choices,
			[Accessibility, Action]() { return Accessibility->IsPressOnce(Action) ? 1 : 0; },
			[Accessibility, Action](int32 Value) { Accessibility->SetPressOnce(Action, Value == 1); }, 0)
			.Help = Help;
	}
}

void UPauseMenuAccessibilityBridge::HandlePage(FName Page)
{
	if (Page == PauseMenuPage::Accessibility)
	{
		ShowExample();
	}
	else
	{
		HideExample();
	}
}

void UPauseMenuAccessibilityBridge::ShowExample()
{
	const UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!Example && PC)
	{
		Example = CreateWidget<USoundCueWidget>(PC, USoundCueWidget::StaticClass());
		if (Example)
		{
			Example->bExample = true;
			Example->SetVisibility(ESlateVisibility::HitTestInvisible);
			Example->AddToViewport(GetDefault<UPauseMenuSettings>()->ZOrder + 1);
		}
	}
	if (Example)
	{
		Example->Lines = USoundCueSubsystem::MakeExample();
	}
}

void UPauseMenuAccessibilityBridge::HideExample()
{
	if (Example)
	{
		Example->RemoveFromParent();
		Example = nullptr;
	}
}

#undef LOCTEXT_NAMESPACE
