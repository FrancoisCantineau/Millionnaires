#include "TitleScreenShipWorldBridge.h"

#include "Core/SaveFrameworkSubsystem.h"
#include "Engine/GameInstance.h"
#include "ShipWorldSettings.h"
#include "System/MillionnaireSaveManager.h"
#include "Text/GameTextSettings.h"
#include "TitleScreenSubsystem.h"

#define LOCTEXT_NAMESPACE "TitleScreenShipWorldBridge"

void UTitleScreenShipWorldBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UTitleScreenSubsystem* Title = Collection.InitializeDependency<UTitleScreenSubsystem>();
	USaveFrameworkSubsystem* Saves = Collection.InitializeDependency<USaveFrameworkSubsystem>();
	const UMillionnaireSaveManager* Manager = Collection.InitializeDependency<UMillionnaireSaveManager>();
	Super::Initialize(Collection);
	if (Title)
	{
		Title->OnDescribeSave.AddUObject(this, &UTitleScreenShipWorldBridge::DescribeSave);
		Title->OnContinue.AddUObject(this, &UTitleScreenShipWorldBridge::HandleContinue);
		Title->OnNewGame.AddUObject(this, &UTitleScreenShipWorldBridge::HandleNewGame);
		if (Manager && GetDefault<UShipWorldSettings>()->bContinueOnStart && Manager->HasSave())
		{
			Title->SkipLaunch(); // the save manager resumes the game by itself
		}
	}
	if (Saves)
	{
		Saves->OnQuerySaveAllowed.AddUObject(this, &UTitleScreenShipWorldBridge::HandleQuerySave);
	}
}

void UTitleScreenShipWorldBridge::Deinitialize()
{
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (UTitleScreenSubsystem* Title = GameInstance->GetSubsystem<UTitleScreenSubsystem>())
		{
			Title->OnDescribeSave.RemoveAll(this);
			Title->OnContinue.RemoveAll(this);
			Title->OnNewGame.RemoveAll(this);
		}
		if (USaveFrameworkSubsystem* Saves = GameInstance->GetSubsystem<USaveFrameworkSubsystem>())
		{
			Saves->OnQuerySaveAllowed.RemoveAll(this);
		}
	}
	Super::Deinitialize();
}

void UTitleScreenShipWorldBridge::DescribeSave(FTitleScreenSave& Save) const
{
	const USaveFrameworkSubsystem* Saves = GetGameInstance()->GetSubsystem<USaveFrameworkSubsystem>();
	FString Level;
	FDateTime SavedAtUtc;
	// Reads the file: a damaged one without a backup is not offered.
	if (!Saves || !Saves->DoesSaveExist(UMillionnaireSaveManager::ShipSlotName)
		|| !Saves->GetSaveInfo(UMillionnaireSaveManager::ShipSlotName, Level, SavedAtUtc))
	{
		return;
	}
	Save.bAvailable = true;
	if (SavedAtUtc.GetTicks() > 0)
	{
		const FDateTime Local = SavedAtUtc + (FDateTime::Now() - FDateTime::UtcNow());
		Save.Detail = FText::Format(GameText::Get(TEXT("TitleScreen.SavedAt"), LOCTEXT("SavedAt", "Saved on {0}")),
			FText::FromString(Local.ToString(TEXT("%d/%m/%Y, %H:%M"))));
	}
}

void UTitleScreenShipWorldBridge::HandleContinue(bool& bHandled) const
{
	UMillionnaireSaveManager* Manager = GetGameInstance()->GetSubsystem<UMillionnaireSaveManager>();
	bHandled |= Manager && Manager->ContinueGame();
}

void UTitleScreenShipWorldBridge::HandleNewGame(const FString& LevelName, bool& bHandled) const
{
	if (UMillionnaireSaveManager* Manager = GetGameInstance()->GetSubsystem<UMillionnaireSaveManager>())
	{
		Manager->NewGame(LevelName);
		bHandled = true;
	}
}

void UTitleScreenShipWorldBridge::HandleQuerySave(FString& OutRefusal) const
{
	const UTitleScreenSubsystem* Title = GetGameInstance()->GetSubsystem<UTitleScreenSubsystem>();
	if (Title && Title->IsHoldingGame())
	{
		OutRefusal = TEXT("the title screen is up");
	}
}

#undef LOCTEXT_NAMESPACE
