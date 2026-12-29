#include "System/MillionnaireSaveManager.h"

#include "Core/PersistentActorComponent.h"
#include "Core/SaveFrameworkSubsystem.h"
#include "Engine/GameInstance.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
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
	FTimerManager& Timers = GetGameInstance()->GetTimerManager();
	GetGameInstance()->GetOnPawnControllerChanged().AddDynamic(this, &UMillionnaireSaveManager::HandlePawnControllerChanged);
	if (Settings && Settings->bContinueOnStart)
	{
		// Once the first level is open: reopening one from here is not possible.
		Timers.SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			ContinueGame();
		}));
	}
	if (Settings && Settings->bAutosave && Settings->AutosaveEveryMinutes > 0.f)
	{
		Timers.SetTimer(PeriodicTimer, this, &UMillionnaireSaveManager::RequestAutosave, Settings->AutosaveEveryMinutes * 60.f, true);
	}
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
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		GameInstance->GetOnPawnControllerChanged().RemoveDynamic(this, &UMillionnaireSaveManager::HandlePawnControllerChanged);
		GameInstance->GetTimerManager().ClearTimer(PeriodicTimer);
		GameInstance->GetTimerManager().ClearTimer(RetryTimer);
	}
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

void UMillionnaireSaveManager::HandlePawnControllerChanged(APawn* Pawn, AController* Controller)
{
	ACharacter* Character = Cast<ACharacter>(Pawn);
	if (!Character || !Controller || !Controller->IsPlayerController() || Character->FindComponentByClass<UPersistentActorComponent>())
	{
		return;
	}
	UPersistentActorComponent* Persistent = NewObject<UPersistentActorComponent>(Character, TEXT("PersistentPlayer"));
	Persistent->PersistentKey = TEXT("Player");
	Character->AddInstanceComponent(Persistent);
	Persistent->RegisterComponent();
}

USaveFrameworkSubsystem* UMillionnaireSaveManager::GetSaveFramework() const
{
	return GetGameInstance() ? GetGameInstance()->GetSubsystem<USaveFrameworkSubsystem>() : nullptr;
}

void UMillionnaireSaveManager::SaveAll()
{
	if (USaveFrameworkSubsystem* SaveFramework = GetSaveFramework())
	{
		SaveFramework->SaveGame(ShipSlotName);
	}
}

void UMillionnaireSaveManager::LoadAll()
{
	if (USaveFrameworkSubsystem* SaveFramework = GetSaveFramework())
	{
		SaveFramework->LoadGame(ShipSlotName);
	}
}

bool UMillionnaireSaveManager::ContinueGame()
{
	USaveFrameworkSubsystem* SaveFramework = GetSaveFramework();
	return SaveFramework && HasSave() && SaveFramework->LoadGameInLevel(ShipSlotName);
}

void UMillionnaireSaveManager::NewGame(const FString& LevelName)
{
	if (USaveFrameworkSubsystem* SaveFramework = GetSaveFramework())
	{
		SaveFramework->StartNewGame(LevelName);
	}
}

bool UMillionnaireSaveManager::HasSave() const
{
	const USaveFrameworkSubsystem* SaveFramework = GetSaveFramework();
	return SaveFramework && SaveFramework->DoesSaveExist(ShipSlotName);
}

void UMillionnaireSaveManager::DeleteSave()
{
	if (USaveFrameworkSubsystem* SaveFramework = GetSaveFramework())
	{
		SaveFramework->DeleteSave(ShipSlotName);
	}
}

void UMillionnaireSaveManager::RequestAutosave()
{
	const USaveFrameworkSubsystem* SaveFramework = GetSaveFramework();
	if (bAutosavePending || !SaveFramework || SaveFramework->IsLoading() || SaveFramework->IsTravelPending())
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
			const USaveFrameworkSubsystem* Framework = Self->GetSaveFramework();
			FString Refusal;
			if (Framework && !Framework->CanSaveNow(Refusal))
			{
				// A bad moment (the player is dying...): a little later.
				UE_LOG(LogShipWorld, Log, TEXT("Autosave put off: %s."), *Refusal);
				Self->GetGameInstance()->GetTimerManager().SetTimer(Self->RetryTimer, Self, &UMillionnaireSaveManager::RequestAutosave, 5.f, false);
				return;
			}
			Self->LastAutosaveTime = FPlatformTime::Seconds();
			UE_LOG(LogShipWorld, Log, TEXT("Autosave."));
			Self->SaveAll();
		}
	});
}
