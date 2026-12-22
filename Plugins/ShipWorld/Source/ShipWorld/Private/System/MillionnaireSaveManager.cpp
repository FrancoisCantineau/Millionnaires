#include "System/MillionnaireSaveManager.h"

#include "Core/SaveFrameworkSubsystem.h"
#include "Engine/GameInstance.h"
#include "Event/GameplayEventBus.h"
#include "ShipWorldModule.h"
#include "ShipWorldSettings.h"
#include "TimerManager.h"
#include "HAL/PlatformTime.h"

const FString UMillionnaireSaveManager::ShipSlotName = TEXT("ShipSave_0");

void UMillionnaireSaveManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<USaveFrameworkSubsystem>();
	Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	const UShipWorldSettings* Settings = GetDefault<UShipWorldSettings>();
	UGameplayEventBus* Bus = GetGameInstance()->GetSubsystem<UGameplayEventBus>();
	if (!Settings || !Settings->bAutosave || !Bus)
	{
		return;
	}
	TWeakObjectPtr<UMillionnaireSaveManager> WeakThis(this);
	for (const FGameplayTag& Tag : Settings->AutosaveOnEvents)
	{
		const FDelegateHandle Handle = Bus->SubscribeNative(Tag, this, [WeakThis](const FEventContext&)
		{
			if (UMillionnaireSaveManager* Self = WeakThis.Get())
			{
				Self->RequestAutosave();
			}
		});
		AutosaveSubscriptions.Emplace(Tag, Handle);
	}
}

void UMillionnaireSaveManager::Deinitialize()
{
	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : AutosaveSubscriptions)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	AutosaveSubscriptions.Reset();
	Super::Deinitialize();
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

bool UMillionnaireSaveManager::HasSave() const
{
	const USaveFrameworkSubsystem* SaveFramework = GetGameInstance()->GetSubsystem<USaveFrameworkSubsystem>();
	return SaveFramework && SaveFramework->DoesSaveExist(ShipSlotName);
}

void UMillionnaireSaveManager::DeleteSave()
{
	if (USaveFrameworkSubsystem* SaveFramework = GetGameInstance()->GetSubsystem<USaveFrameworkSubsystem>())
	{
		SaveFramework->DeleteSave(ShipSlotName);
	}
}

void UMillionnaireSaveManager::RequestAutosave()
{
	const USaveFrameworkSubsystem* SaveFramework = GetGameInstance()->GetSubsystem<USaveFrameworkSubsystem>();
	if (bAutosavePending || (SaveFramework && SaveFramework->IsLoading()))
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	const float MinInterval = GetDefault<UShipWorldSettings>()->AutosaveMinIntervalSeconds;
	if (Now - LastAutosaveTime < MinInterval)
	{
		UE_LOG(LogShipWorld, Verbose, TEXT("Autosave skipped: last one %.0f s ago."), Now - LastAutosaveTime);
		return;
	}

	// Next frame: the event that asked for it is usually published in the middle of a change.
	bAutosavePending = true;
	TWeakObjectPtr<UMillionnaireSaveManager> WeakThis(this);
	GetGameInstance()->GetTimerManager().SetTimerForNextTick([WeakThis]()
	{
		if (UMillionnaireSaveManager* Self = WeakThis.Get())
		{
			Self->bAutosavePending = false;
			Self->LastAutosaveTime = FPlatformTime::Seconds();
			UE_LOG(LogShipWorld, Log, TEXT("Autosave."));
			Self->SaveAll();
		}
	});
}
