#include "PauseMenuCameraFeelBridge.h"

#include "CameraFeelComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "PauseMenuSubsystem.h"
#include "PauseMenuTypes.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PauseMenuCameraFeelBridge"

void UPauseMenuCameraFeelBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UPauseMenuSubsystem* Menu = Collection.InitializeDependency<UPauseMenuSubsystem>();
	Super::Initialize(Collection);
	if (Menu)
	{
		Menu->OnGatherOptions.AddUObject(this, &UPauseMenuCameraFeelBridge::Gather);
		Menu->OnPlayerPawnChanged.AddUObject(this, &UPauseMenuCameraFeelBridge::HandlePawn);
	}
}

void UPauseMenuCameraFeelBridge::Deinitialize()
{
	if (UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(this))
	{
		Menu->OnGatherOptions.RemoveAll(this);
		Menu->OnPlayerPawnChanged.RemoveAll(this);
	}
	Super::Deinitialize();
}

void UPauseMenuCameraFeelBridge::HandlePawn(APawn* Pawn)
{
	// Only to turn it off: a character that has it off in its Blueprint keeps it off.
	UCameraFeelComponent* Feel = Pawn ? Pawn->FindComponentByClass<UCameraFeelComponent>() : nullptr;
	if (Feel && !GetDefault<UPauseMenuCameraPreferences>()->bCameraMoves)
	{
		Feel->SetCameraFeelEnabled(false);
	}
}

void UPauseMenuCameraFeelBridge::Gather(FPauseMenuRows& Rows)
{
	const UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(this);
	const APawn* Pawn = Menu ? Menu->GetPlayerPawn() : nullptr;
	if (!Pawn || !Pawn->FindComponentByClass<UCameraFeelComponent>())
	{
		return;
	}
	Rows.AddToggle(PauseMenuPage::Display, TEXT("CameraMoves"), GameText::Get(TEXT("PauseMenu.CameraMoves"), LOCTEXT("CameraMoves", "Camera sways with the steps")),
		[]() { return GetDefault<UPauseMenuCameraPreferences>()->bCameraMoves; },
		[this](bool bValue)
		{
			UPauseMenuCameraPreferences* Preferences = GetMutableDefault<UPauseMenuCameraPreferences>();
			Preferences->bCameraMoves = bValue;
			Preferences->SaveConfig();
			const UPauseMenuSubsystem* Owner = UPauseMenuSubsystem::Get(this);
			const APawn* Body = Owner ? Owner->GetPlayerPawn() : nullptr;
			if (UCameraFeelComponent* Feel = Body ? Body->FindComponentByClass<UCameraFeelComponent>() : nullptr)
			{
				Feel->SetCameraFeelEnabled(bValue);
			}
		}, true)
		.Help = GameText::Get(TEXT("PauseMenu.CameraMoves.Help"), LOCTEXT("CameraMovesHelp", "Turn it off if the game makes you feel sick."));
}

#undef LOCTEXT_NAMESPACE
