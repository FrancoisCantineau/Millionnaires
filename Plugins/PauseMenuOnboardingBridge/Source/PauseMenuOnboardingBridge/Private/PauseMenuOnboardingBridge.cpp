#include "PauseMenuOnboardingBridge.h"

#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameplayTagContainer.h"
#include "InputCoreTypes.h"
#include "OnboardingSettings.h"
#include "OnboardingSubsystem.h"
#include "Input/PlayerDevice.h"
#include "PauseMenuOnboardingTags.h"
#include "PauseMenuSettings.h"
#include "PauseMenuSubsystem.h"
#include "PauseMenuTypes.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PauseMenuOnboardingBridge"

void UPauseMenuOnboardingBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UPauseMenuSubsystem* Menu = Collection.InitializeDependency<UPauseMenuSubsystem>();
	Super::Initialize(Collection);
	if (Menu)
	{
		Menu->OnGatherOptions.AddUObject(this, &UPauseMenuOnboardingBridge::Gather);
		Menu->OnPageShown.AddUObject(this, &UPauseMenuOnboardingBridge::HandlePageShown);
	}
}

void UPauseMenuOnboardingBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(this))
	{
		Onboarding->RegisterTextToken(this, TEXT("MenuKey"), []() -> FText
		{
			const UPauseMenuSettings* Settings = GetDefault<UPauseMenuSettings>();
			return PlayerDevice::GetKeyName(PlayerDevice::PickKey(Settings->PauseKeys, PlayerDevice::IsUsingGamepad()));
		});
	}
}

void UPauseMenuOnboardingBridge::Deinitialize()
{
	if (UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(this))
	{
		Menu->OnGatherOptions.RemoveAll(this);
		Menu->OnPageShown.RemoveAll(this);
	}
	if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(this))
	{
		Onboarding->UnregisterTextTokens(this);
	}
	Super::Deinitialize();
}

void UPauseMenuOnboardingBridge::HandlePageShown(FName Page)
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		Bus->PublishEventWithDetails(PauseMenuOnboardingTags::Event_PauseMenu_PageShown, nullptr, FGameplayTagContainer(), 0.f, Page);
	}
}

void UPauseMenuOnboardingBridge::Gather(FPauseMenuRows& Rows)
{
	const UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(this);
	if (!Onboarding || Onboarding->GetLessons().IsEmpty())
	{
		return; // nothing to teach in this game
	}
	Rows.AddHeading(PauseMenuPage::Interface, GameText::Get(TEXT("PauseMenu.Guide"), LOCTEXT("Guide", "Guidance")));

	// Same order as EOnboardingHintMode.
	const TArray<FText> Modes = {
		GameText::Get(TEXT("PauseMenu.Guide.Full"), LOCTEXT("Full", "Voice and text")),
		GameText::Get(TEXT("PauseMenu.Guide.Diegetic"), LOCTEXT("Diegetic", "Voice only")),
		GameText::Get(TEXT("PauseMenu.Guide.Off"), LOCTEXT("Off", "None"))
	};
	Rows.AddChoice(PauseMenuPage::Interface, TEXT("GuideMode"), GameText::Get(TEXT("PauseMenu.Guide.Mode"), LOCTEXT("Mode", "Advice")), Modes,
		[this]() -> int32
		{
			const UOnboardingSubsystem* Current = UOnboardingSubsystem::Get(this);
			return Current ? static_cast<int32>(Current->GetHintMode()) : 0;
		},
		[this](int32 Index)
		{
			if (UOnboardingSubsystem* Current = UOnboardingSubsystem::Get(this))
			{
				Current->SetHintMode(static_cast<EOnboardingHintMode>(FMath::Clamp(Index, 0, static_cast<int32>(EOnboardingHintMode::Off))));
			}
		}, static_cast<int32>(GetDefault<UOnboardingSettings>()->DefaultHintMode))
		.Help = GameText::Get(TEXT("PauseMenu.Guide.Mode.Help"), LOCTEXT("ModeHelp", "Advice only comes when you need it. The ship goes on either way."));

	if (Onboarding->IsScenarioRunning())
	{
		Rows.AddAction(PauseMenuPage::Interface, TEXT("GuideSkip"), GameText::Get(TEXT("PauseMenu.Guide.Skip"), LOCTEXT("Skip", "Skip the introduction")),
			[this]()
			{
				if (UOnboardingSubsystem* Current = UOnboardingSubsystem::Get(this))
				{
					Current->SkipScenario();
				}
			})
			.Help = GameText::Get(TEXT("PauseMenu.Guide.Skip.Help"), LOCTEXT("SkipHelp", "You already know: the first breakdown comes now."));
	}
	Rows.AddAction(PauseMenuPage::Interface, TEXT("GuideRepeat"), GameText::Get(TEXT("PauseMenu.Guide.Repeat"), LOCTEXT("Repeat", "Hear the advice again")),
		[this]()
		{
			if (UOnboardingSubsystem* Current = UOnboardingSubsystem::Get(this))
			{
				Current->RepeatLessons();
			}
		})
		.Help = GameText::Get(TEXT("PauseMenu.Guide.Repeat.Help"), LOCTEXT("RepeatHelp", "Everything will be explained again, each thing at its moment."));
}

#undef LOCTEXT_NAMESPACE
