#include "EndingsShipWorldBridge.h"

#include "EndingSubsystem.h"
#include "Engine/GameInstance.h"
#include "System/MillionnaireSaveManager.h"

void UEndingsShipWorldBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UEndingSubsystem* Endings = Collection.InitializeDependency<UEndingSubsystem>();
	Super::Initialize(Collection);
	if (Endings)
	{
		NewGameHandle = Endings->OnNewGame.AddUObject(this, &UEndingsShipWorldBridge::HandleNewGame);
	}
}

void UEndingsShipWorldBridge::Deinitialize()
{
	const UGameInstance* GameInstance = GetGameInstance();
	if (UEndingSubsystem* Endings = GameInstance ? GameInstance->GetSubsystem<UEndingSubsystem>() : nullptr)
	{
		Endings->OnNewGame.Remove(NewGameHandle);
	}
	Super::Deinitialize();
}

void UEndingsShipWorldBridge::HandleNewGame(bool& bHandled) const
{
	const UGameInstance* GameInstance = GetGameInstance();
	if (UMillionnaireSaveManager* Manager = GameInstance ? GameInstance->GetSubsystem<UMillionnaireSaveManager>() : nullptr)
	{
		Manager->NewGame(FString());
		bHandled = true;
	}
}
