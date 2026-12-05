#include "System/MillionnaireSaveManager.h"

#include "Core/SaveFrameworkSubsystem.h"

const FString UMillionnaireSaveManager::ShipSlotName = TEXT("ShipSave_0");

void UMillionnaireSaveManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<USaveFrameworkSubsystem>();
	Super::Initialize(Collection);
}

void UMillionnaireSaveManager::SaveAll()
{
	if (USaveFrameworkSubsystem* SaveFramework = GetGameInstance()->GetSubsystem<USaveFrameworkSubsystem>())
	{
		SaveFramework->SaveGame(ShipSlotName);
	}
}

void UMillionnaireSaveManager::LoadAll()
{
	if (USaveFrameworkSubsystem* SaveFramework = GetGameInstance()->GetSubsystem<USaveFrameworkSubsystem>())
	{
		SaveFramework->LoadGame(ShipSlotName);
	}
}
