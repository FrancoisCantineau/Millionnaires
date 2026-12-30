#include "PauseMenuPlayerHUDBridge.h"

#include "Engine/World.h"
#include "PauseMenuKeys.h"
#include "PauseMenuOptions.h"
#include "PauseMenuSubsystem.h"
#include "PauseMenuTypes.h"
#include "PlayerHUDSettings.h"
#include "PlayerHUDSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PauseMenuPlayerHUDBridge"

void UPauseMenuPlayerHUDBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UPauseMenuSubsystem* Menu = Collection.InitializeDependency<UPauseMenuSubsystem>();
	Super::Initialize(Collection);
	if (Menu)
	{
		Menu->OnGatherOptions.AddUObject(this, &UPauseMenuPlayerHUDBridge::Gather);
	}
}

void UPauseMenuPlayerHUDBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	const UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(this);
	const UPauseMenuOptions* Options = Menu ? Menu->GetOptions() : nullptr;
	UPauseMenuKeys* Keys = Options ? Options->GetKeys() : nullptr;
	if (!Keys || CheckKeyIds.Num() > 0)
	{
		return;
	}
	const TArray<FKey> CheckKeys = GetDefault<UPlayerHUDSettings>()->CheckKeys;
	for (int32 Index = 0; Index < CheckKeys.Num(); ++Index)
	{
		const FName Id(*FString::Printf(TEXT("HUD.Check.%d"), Index));
		CheckKeyIds.Add(Id);
		Keys->AddExternalKey(Id, GameText::Get(TEXT("PauseMenu.Key.HUDCheck"), LOCTEXT("HUDCheck", "Show health, weapon and mission")), CheckKeys[Index],
			[Index](const FKey& Key)
			{
				// In memory only. The original comes back when the level ends.
				TArray<FKey>& Used = GetMutableDefault<UPlayerHUDSettings>()->CheckKeys;
				if (Used.IsValidIndex(Index))
				{
					Used[Index] = Key;
				}
			});
	}
}

void UPauseMenuPlayerHUDBridge::Deinitialize()
{
	if (UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(this))
	{
		Menu->OnGatherOptions.RemoveAll(this);
		const UPauseMenuOptions* Options = Menu->GetOptions();
		if (UPauseMenuKeys* Keys = Options ? Options->GetKeys() : nullptr)
		{
			for (const FName Id : CheckKeyIds)
			{
				Keys->RemoveExternalKey(Id);
			}
		}
	}
	CheckKeyIds.Reset();
	Super::Deinitialize();
}

void UPauseMenuPlayerHUDBridge::Gather(FPauseMenuRows& Rows)
{
	UPlayerHUDSubsystem* HUD = UPlayerHUDSubsystem::Get(this);
	if (!HUD || !GetDefault<UPlayerHUDSettings>()->bShowHUD)
	{
		return;
	}
	const FName Page = PauseMenuPage::Interface;
	Rows.AddPage(Page, GameText::Get(TEXT("PauseMenu.Page.Interface"), LOCTEXT("PageInterface", "Subtitles and information")), 60);
	Rows.AddHeading(Page, GameText::Get(TEXT("PauseMenu.HUD.Heading"), LOCTEXT("Heading", "Information on screen")));
	Rows.AddToggle(Page, TEXT("HUD"), GameText::Get(TEXT("PauseMenu.HUD"), LOCTEXT("HUD", "Show the information")),
		[HUD]() { return HUD->IsHUDShown(); }, [HUD](bool bValue) { HUD->SetHUDShown(bValue); }, true)
		.Help = GameText::Get(TEXT("PauseMenu.HUD.Help"), LOCTEXT("HUDHelp", "Health, lamp, weapon and mission only appear when they change."));
	Rows.AddSlider(Page, TEXT("HUDScale"), GameText::Get(TEXT("PauseMenu.HUD.Scale"), LOCTEXT("Scale", "Size of the information")), 0.7f, 2.f, 0.1f,
		[]() { return GetDefault<UPlayerHUDPreferences>()->Scale; }, [HUD](float Value) { HUD->SetHUDScale(Value); }, 1.f);
	Rows.AddSlider(Page, TEXT("HUDOpacity"), GameText::Get(TEXT("PauseMenu.HUD.Opacity"), LOCTEXT("Opacity", "Opacity of the information")), 0.2f, 1.f, 0.1f,
		[]() { return GetDefault<UPlayerHUDPreferences>()->Opacity; }, [HUD](float Value) { HUD->SetHUDOpacity(Value); }, 1.f);
	Rows.AddToggle(Page, TEXT("HUDBackground"), GameText::Get(TEXT("PauseMenu.HUD.Background"), LOCTEXT("Background", "Dark background behind the information")),
		[]() { return GetDefault<UPlayerHUDPreferences>()->bTextBackground; }, [HUD](bool bValue) { HUD->SetTextBackground(bValue); }, false);
	Rows.AddToggle(Page, TEXT("HUDMarks"), GameText::Get(TEXT("PauseMenu.HUD.Marks"), LOCTEXT("Marks", "Signs beside the warnings")),
		[]() { return GetDefault<UPlayerHUDPreferences>()->bAlertMarks; }, [HUD](bool bValue) { HUD->SetAlertMarks(bValue); }, false)
		.Help = GameText::Get(TEXT("PauseMenu.HUD.Marks.Help"), LOCTEXT("MarksHelp", "! for low, !! for critical: no need to tell the colors apart."));
}

#undef LOCTEXT_NAMESPACE
