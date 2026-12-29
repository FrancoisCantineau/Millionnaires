#include "PauseMenuShipWorldBridge.h"

#include "Core/SaveFrameworkSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "PauseMenuSubsystem.h"
#include "System/MillionnaireSaveManager.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PauseMenuShipWorldBridge"

namespace PauseMenuSaveBridgePrivate
{
	template <typename T>
	static T* GetSaves(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext->GetWorld();
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<T>() : nullptr;
	}
}

void UPauseMenuShipWorldBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UPauseMenuSubsystem* Menu = Collection.InitializeDependency<UPauseMenuSubsystem>();
	Super::Initialize(Collection);
	if (Menu)
	{
		Menu->OnDescribeSave.AddUObject(this, &UPauseMenuShipWorldBridge::DescribeSave);
		Menu->OnSave.AddUObject(this, &UPauseMenuShipWorldBridge::HandleSave);
		Menu->OnLoad.AddUObject(this, &UPauseMenuShipWorldBridge::HandleLoad);
	}
}

void UPauseMenuShipWorldBridge::Deinitialize()
{
	if (UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(this))
	{
		Menu->OnDescribeSave.RemoveAll(this);
		Menu->OnSave.RemoveAll(this);
		Menu->OnLoad.RemoveAll(this);
	}
	Super::Deinitialize();
}

void UPauseMenuShipWorldBridge::DescribeSave(FPauseMenuSave& Save) const
{
	const USaveFrameworkSubsystem* Saves = PauseMenuSaveBridgePrivate::GetSaves<USaveFrameworkSubsystem>(this);
	if (!Saves)
	{
		return;
	}
	FString Refusal;
	Save.bSupported = true;
	Save.bCanSave = Saves->CanSaveNow(Refusal);

	// Reads the file: a damaged one without a backup is not offered.
	FString Level;
	FDateTime SavedAtUtc;
	if (!Saves->DoesSaveExist(UMillionnaireSaveManager::ShipSlotName)
		|| !Saves->GetSaveInfo(UMillionnaireSaveManager::ShipSlotName, Level, SavedAtUtc))
	{
		Save.Detail = GameText::Get(TEXT("PauseMenu.NeverSaved"), LOCTEXT("NeverSaved", "This game has not been saved yet."));
		return;
	}
	Save.bAvailable = true;
	if (SavedAtUtc.GetTicks() > 0)
	{
		const FDateTime Local = SavedAtUtc + (FDateTime::Now() - FDateTime::UtcNow());
		Save.Detail = FText::Format(GameText::Get(TEXT("PauseMenu.SavedAt"), LOCTEXT("SavedAt", "Last save: {0}")),
			FText::FromString(Local.ToString(TEXT("%d/%m/%Y, %H:%M"))));
	}
}

void UPauseMenuShipWorldBridge::HandleSave(bool& bDone)
{
	USaveFrameworkSubsystem* Saves = PauseMenuSaveBridgePrivate::GetSaves<USaveFrameworkSubsystem>(this);
	UMillionnaireSaveManager* Manager = PauseMenuSaveBridgePrivate::GetSaves<UMillionnaireSaveManager>(this);
	if (!Saves || !Manager)
	{
		return;
	}
	bLastSaveWorked = false;
	Saves->OnGameSaved.AddUniqueDynamic(this, &UPauseMenuShipWorldBridge::HandleGameSaved);
	Manager->SaveAll();
	Saves->OnGameSaved.RemoveDynamic(this, &UPauseMenuShipWorldBridge::HandleGameSaved);
	bDone |= bLastSaveWorked;
}

void UPauseMenuShipWorldBridge::HandleGameSaved(const FString& SlotName, bool bSuccess)
{
	bLastSaveWorked = bSuccess;
}

void UPauseMenuShipWorldBridge::HandleLoad(bool& bDone) const
{
	UMillionnaireSaveManager* Manager = PauseMenuSaveBridgePrivate::GetSaves<UMillionnaireSaveManager>(this);
	bDone |= Manager && Manager->ContinueGame();
}

#undef LOCTEXT_NAMESPACE
