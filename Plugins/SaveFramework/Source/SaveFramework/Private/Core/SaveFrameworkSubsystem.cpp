#include "Core/SaveFrameworkSubsystem.h"
#include "SaveFrameworkLog.h"
#include "Core/ISaveable.h"
#include "Core/SaveFrameworkSaveGame.h"
#include "Core/SaveableRegistrySubsystem.h"
#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Core/SaveGuidComponent.h"
#include "Runtime/SaveFrameworkWorldState.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

void USaveFrameworkSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Collection.InitializeDependency<USaveFrameworkWorldState>();
	Super::Initialize(Collection);
	if (!FParse::Value(FCommandLine::Get(), TEXT("SaveSlotPrefix="), FilePrefix) && GetGameInstance() && GetGameInstance()->GetName().StartsWith(TEXT("GameTestInstance")))
	{
		FilePrefix = TEXT("AutoTest");
	}
	FWorldDelegates::OnWorldInitializedActors.AddWeakLambda(this, [this](const auto& Params)
	{
		OnWorldActorsInitialized(Params.World);
	});
}

void USaveFrameworkSubsystem::Deinitialize()
{
	FWorldDelegates::OnWorldInitializedActors.RemoveAll(this);
	Super::Deinitialize();
}

FString USaveFrameworkSubsystem::GetCurrentLevelPackageName() const
{
	const UWorld* World = GetWorld();
	return World ? UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()) : FString();
}

bool USaveFrameworkSubsystem::CanSaveNow(FString& OutRefusal) const
{
	OutRefusal.Reset();
	if (bIsLoading || IsTravelPending())
	{
		OutRefusal = TEXT("a load is in progress");
		return false;
	}
	OnQuerySaveAllowed.Broadcast(OutRefusal);
	return OutRefusal.IsEmpty();
}

void USaveFrameworkSubsystem::SaveGame(const FString& SlotName)
{
	USaveableRegistrySubsystem* Registry = GetGameInstance() ? GetGameInstance()->GetSubsystem<USaveableRegistrySubsystem>() : nullptr;
	USaveFrameworkWorldState* WorldState = GetGameInstance() ? GetGameInstance()->GetSubsystem<USaveFrameworkWorldState>() : nullptr;
	if (!Registry || !WorldState)
	{
		OnGameSaved.Broadcast(SlotName, false);
		return;
	}
	FString Refusal;
	if (!CanSaveNow(Refusal))
	{
		UE_LOG(LogSaveFramework, Log, TEXT("SaveFramework: slot '%s' not saved now, %s."), *SlotName, *Refusal);
		OnGameSaved.Broadcast(SlotName, false);
		return;
	}

	// Always a new file: loading leaves the state of every actor that is not there in the WorldState
	// (step 2), so nothing is lost, and the records of another game never leak into this one.
	USaveFrameworkSaveGame* SaveGameObject = Cast<USaveFrameworkSaveGame>(
		UGameplayStatics::CreateSaveGameObject(USaveFrameworkSaveGame::StaticClass()));
	if (!SaveGameObject)
	{
		OnGameSaved.Broadcast(SlotName, false);
		return;
	}
	SaveGameObject->SaveVersion = CurrentSaveVersion;
	SaveGameObject->GameVersion = GameVersion;
	SaveGameObject->SavedAtUtc = FDateTime::UtcNow();
	SaveGameObject->LevelName = GetCurrentLevelPackageName();

	// 1) Every currently loaded saveable gets a fresh, complete record.
	for (const TWeakObjectPtr<USaveGuidComponent>& WeakComp : Registry->GetRegisteredComponents())
	{
		USaveGuidComponent* Comp = WeakComp.Get();
		AActor* Actor = Comp ? Comp->GetOwner() : nullptr;
		if (!Actor)
		{
			continue;
		}

		const FGuid Id = Comp->GetSaveId();
		if (!Id.IsValid())
		{
			UE_LOG(LogSaveFramework, Warning, TEXT("SaveFramework: %s is registered but has no valid GUID, skipping."), *Actor->GetName());
			continue;
		}

		FSaveFrameworkRecord Record;
		Record.Transform = Actor->GetActorTransform();
		Record.bActive = !Actor->IsHidden();

		if (Actor->Implements<USaveable>())
		{
			Record.State = ISaveable::Execute_CaptureState(Actor);
		}

		SaveGameObject->Records.Add(Id, Record);
	}

	// 2) Anything still pending in the WorldState belongs to an actor that
	// is NOT currently loaded. Both channels (generic + custom) must still
	// reach disk, or they're lost the moment the game closes.
	for (const auto& Pair : WorldState->GetAllPendingStates())
	{
		FSaveFrameworkRecord& Record = SaveGameObject->Records.FindOrAdd(Pair.Key);
		Record.Transform = Pair.Value.Transform;
		Record.bActive = Pair.Value.bActive;
	}
	for (const auto& Pair : WorldState->GetAllPendingCustomStates())
	{
		FSaveFrameworkRecord& Record = SaveGameObject->Records.FindOrAdd(Pair.Key);
		Record.State = Pair.Value;
	}

	// 3) Session-long global systems (a quest manager, an economy system...)
	// — no load/unload cycle, no WorldState involved, just capture directly.
	if (UGlobalSaveableRegistrySubsystem* GlobalRegistry = GetGameInstance()->GetSubsystem<UGlobalSaveableRegistrySubsystem>())
	{
		for (const auto& Pair : GlobalRegistry->GetRegistered())
		{
			UObject* Obj = Pair.Value.Get();
			if (Obj && Obj->Implements<USaveable>())
			{
				SaveGameObject->GlobalRecords.Add(Pair.Key, ISaveable::Execute_CaptureState(Obj));
			}
		}
		// A key loaded but not registered yet (its owner is not spawned) keeps the loaded state.
		for (const auto& Pair : GlobalRegistry->GetPendingStates())
		{
			if (!GlobalRegistry->GetRegistered().Contains(Pair.Key))
			{
				SaveGameObject->GlobalRecords.Add(Pair.Key, Pair.Value);
			}
		}
	}

	// The file being replaced becomes the backup, in case the game stops in the middle of the write.
	TArray<uint8> PreviousFile;
	if (UGameplayStatics::DoesSaveGameExist(GetFileSlot(SlotName), 0) && UGameplayStatics::LoadDataFromSlot(PreviousFile, GetFileSlot(SlotName), 0) && PreviousFile.Num() > 0)
	{
		UGameplayStatics::SaveDataToSlot(PreviousFile, GetBackupSlot(SlotName), 0);
	}

	const bool bSaved = UGameplayStatics::SaveGameToSlot(SaveGameObject, GetFileSlot(SlotName), 0);
	UE_LOG(LogSaveFramework, Log, TEXT("SaveFramework: saved slot '%s' (%d actors, %d systems) %s."), *SlotName,
		SaveGameObject->Records.Num(), SaveGameObject->GlobalRecords.Num(), bSaved ? TEXT("OK") : TEXT("FAILED"));
	OnGameSaved.Broadcast(SlotName, bSaved);
}

bool USaveFrameworkSubsystem::DoesSaveExist(const FString& SlotName) const
{
	return UGameplayStatics::DoesSaveGameExist(GetFileSlot(SlotName), 0) || UGameplayStatics::DoesSaveGameExist(GetBackupSlot(SlotName), 0);
}

void USaveFrameworkSubsystem::DeleteSave(const FString& SlotName)
{
	if (UGameplayStatics::DoesSaveGameExist(GetFileSlot(SlotName), 0))
	{
		UGameplayStatics::DeleteGameInSlot(GetFileSlot(SlotName), 0);
	}
	if (UGameplayStatics::DoesSaveGameExist(GetBackupSlot(SlotName), 0))
	{
		UGameplayStatics::DeleteGameInSlot(GetBackupSlot(SlotName), 0);
	}
	if (UGlobalSaveableRegistrySubsystem* GlobalRegistry = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGlobalSaveableRegistrySubsystem>() : nullptr)
	{
		GlobalRegistry->ClearPendingStates();
	}
}

USaveFrameworkSaveGame* USaveFrameworkSubsystem::ReadSlot(const FString& SlotName) const
{
	USaveFrameworkSaveGame* SaveGameObject = nullptr;
	for (const FString& File : { GetFileSlot(SlotName), GetBackupSlot(SlotName) })
	{
		if (!UGameplayStatics::DoesSaveGameExist(File, 0))
		{
			continue;
		}
		SaveGameObject = Cast<USaveFrameworkSaveGame>(UGameplayStatics::LoadGameFromSlot(File, 0));
		if (SaveGameObject)
		{
			break;
		}
		UE_LOG(LogSaveFramework, Error, TEXT("SaveFramework: file '%s' cannot be read."), *File);
	}
	if (!SaveGameObject)
	{
		return nullptr;
	}

	if (SaveGameObject->SaveVersion > CurrentSaveVersion)
	{
		UE_LOG(LogSaveFramework, Error, TEXT("SaveFramework: slot '%s' was written by a newer version (%d > %d), not loaded."),
			*SlotName, SaveGameObject->SaveVersion, CurrentSaveVersion);
		return nullptr;
	}
	if (SaveGameObject->SaveVersion < CurrentSaveVersion)
	{
		UE_LOG(LogSaveFramework, Log, TEXT("SaveFramework: migrating slot '%s' from version %d."), *SlotName, SaveGameObject->SaveVersion);
		OnMigrateSave.Broadcast(SaveGameObject, SaveGameObject->SaveVersion);
		SaveGameObject->SaveVersion = CurrentSaveVersion;
	}
	return SaveGameObject;
}

bool USaveFrameworkSubsystem::GetSaveInfo(const FString& SlotName, FString& OutLevelName, FDateTime& OutSavedAtUtc) const
{
	const USaveFrameworkSaveGame* SaveGameObject = ReadSlot(SlotName);
	if (!SaveGameObject)
	{
		return false;
	}
	OutLevelName = SaveGameObject->LevelName;
	OutSavedAtUtc = SaveGameObject->SavedAtUtc;
	return true;
}

void USaveFrameworkSubsystem::LoadGame(const FString& SlotName)
{
	ApplySave(ReadSlot(SlotName), SlotName);
}

bool USaveFrameworkSubsystem::LoadGameInLevel(const FString& SlotName)
{
	USaveFrameworkSaveGame* SaveGameObject = ReadSlot(SlotName);
	if (!SaveGameObject)
	{
		OnGameLoaded.Broadcast(SlotName, false);
		return false;
	}
	PendingLoad = SaveGameObject;
	PendingLoadSlot = SlotName;
	TravelTo(SaveGameObject->LevelName);
	return true;
}

void USaveFrameworkSubsystem::StartNewGame(const FString& LevelName)
{
	PendingLoad = nullptr;
	TravelTo(LevelName);
}

void USaveFrameworkSubsystem::TravelTo(const FString& LevelName)
{
	FString Target = LevelName;
	if (Target.IsEmpty() || (FPackageName::IsValidLongPackageName(Target) && !FPackageName::DoesPackageExist(Target)))
	{
		if (!Target.IsEmpty())
		{
			UE_LOG(LogSaveFramework, Warning, TEXT("SaveFramework: level '%s' does not exist any more, using the current one."), *Target);
		}
		Target = GetCurrentLevelPackageName();
	}
	bResetOnNextWorld = true;
	UGameplayStatics::OpenLevel(GetWorld(), FName(*Target));
}

void USaveFrameworkSubsystem::OnWorldActorsInitialized(const UWorld* World)
{
	if (!World || !World->IsGameWorld() || World->GetGameInstance() != GetGameInstance())
	{
		return;
	}
	if (!bBaselineCaptured)
	{
		CaptureBaseline();
	}
	if (!bResetOnNextWorld)
	{
		return;
	}
	bResetOnNextWorld = false;

	// The level left behind has just deposited the state of its actors: it belongs to the abandoned game.
	if (USaveFrameworkWorldState* WorldState = GetGameInstance()->GetSubsystem<USaveFrameworkWorldState>())
	{
		WorldState->ClearPendingStates();
	}
	if (UGlobalSaveableRegistrySubsystem* GlobalRegistry = GetGameInstance()->GetSubsystem<UGlobalSaveableRegistrySubsystem>())
	{
		GlobalRegistry->ClearPendingStates();
	}
	RestoreBaseline();

	if (PendingLoad)
	{
		// Systems restore into a level that is already running: the actors begin play first, then the
		// next tick everything that belongs to the level registers, then comes the save.
		GetGameInstance()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			GetGameInstance()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &USaveFrameworkSubsystem::ApplyPendingLoad));
		}));
	}
}

void USaveFrameworkSubsystem::ApplyPendingLoad()
{
	USaveFrameworkSaveGame* SaveGameObject = PendingLoad;
	PendingLoad = nullptr;
	if (SaveGameObject)
	{
		ApplySave(SaveGameObject, PendingLoadSlot);
	}
}

void USaveFrameworkSubsystem::CaptureBaseline()
{
	bBaselineCaptured = true;
	const UGlobalSaveableRegistrySubsystem* GlobalRegistry = GetGameInstance()->GetSubsystem<UGlobalSaveableRegistrySubsystem>();
	if (!GlobalRegistry)
	{
		return;
	}
	for (const auto& Pair : GlobalRegistry->GetRegistered())
	{
		UObject* Object = Pair.Value.Get();
		if (Object && Object->Implements<USaveable>())
		{
			Baseline.Add(Pair.Key, ISaveable::Execute_CaptureState(Object));
		}
	}
}

void USaveFrameworkSubsystem::RestoreBaseline()
{
	UGlobalSaveableRegistrySubsystem* GlobalRegistry = GetGameInstance()->GetSubsystem<UGlobalSaveableRegistrySubsystem>();
	if (!GlobalRegistry)
	{
		return;
	}
	TGuardValue<bool> LoadingGuard(bIsLoading, true);
	for (const TPair<FName, FInstancedStruct>& Pair : Baseline)
	{
		const TWeakObjectPtr<UObject>* Found = GlobalRegistry->GetRegistered().Find(Pair.Key);
		UObject* Object = Found ? Found->Get() : nullptr;
		if (Object && Object->Implements<USaveable>())
		{
			ISaveable::Execute_RestoreState(Object, Pair.Value);
		}
	}
}

void USaveFrameworkSubsystem::ApplySave(USaveFrameworkSaveGame* SaveGameObject, const FString& SlotName)
{
	if (!SaveGameObject)
	{
		OnGameLoaded.Broadcast(SlotName, false);
		return;
	}

	USaveableRegistrySubsystem* Registry = GetGameInstance() ? GetGameInstance()->GetSubsystem<USaveableRegistrySubsystem>() : nullptr;
	USaveFrameworkWorldState* WorldState = GetGameInstance() ? GetGameInstance()->GetSubsystem<USaveFrameworkWorldState>() : nullptr;
	if (!Registry || !WorldState)
	{
		OnGameLoaded.Broadcast(SlotName, false);
		return;
	}

	{
		TGuardValue<bool> LoadingGuard(bIsLoading, true);

		// Whatever was waiting belongs to the game being replaced.
		WorldState->ClearPendingStates();

		for (const auto& Pair : SaveGameObject->Records)
		{
			const FGuid& Id = Pair.Key;
			const FSaveFrameworkRecord& Record = Pair.Value;

			USaveGuidComponent* LoadedComp = Registry->FindByGuid(Id);

			if (LoadedComp)
			{
				// Actor exists right now: apply immediately.
				if (LoadedComp->TracksGenericState())
				{
					LoadedComp->ApplyTransform(Record.Transform);
					LoadedComp->ApplyActive(Record.bActive);
				}

				AActor* Actor = LoadedComp->GetOwner();
				if (Actor && Actor->Implements<USaveable>())
				{
					ISaveable::Execute_RestoreState(Actor, Record.State);
				}
			}
			else
			{
				// Actor isn't loaded: hand its state to the WorldState so both
				// channels get applied automatically whenever it eventually
				// loads — including later in this same session.
				FSaveableStatePatch Patch;
				Patch.bHasTransform = true;
				Patch.Transform = Record.Transform;
				Patch.bHasActive = true;
				Patch.bActive = Record.bActive;
				WorldState->SetState(Id, Patch);

				// Custom state may be empty (actor never implemented ISaveable) —
				// harmless to queue it regardless, SaveGuidComponent only
				// consumes it if the actor implements ISaveable when it loads.
				WorldState->ApplyCustomState(Id, Record.State);
			}
		}

		// Session-long global systems.
		if (UGlobalSaveableRegistrySubsystem* GlobalRegistry = GetGameInstance()->GetSubsystem<UGlobalSaveableRegistrySubsystem>())
		{
			for (const auto& Pair : SaveGameObject->GlobalRecords)
			{
				if (const TWeakObjectPtr<UObject>* Found = GlobalRegistry->GetRegistered().Find(Pair.Key))
				{
					UObject* Obj = Found->Get();
					if (Obj && Obj->Implements<USaveable>())
					{
						ISaveable::Execute_RestoreState(Obj, Pair.Value);
						continue;
					}
				}
				// Not there yet (e.g. the player is spawned after the load): applied when it registers.
				GlobalRegistry->SetPendingState(Pair.Key, Pair.Value);
			}
		}
	}

	UE_LOG(LogSaveFramework, Log, TEXT("SaveFramework: loaded slot '%s'."), *SlotName);
	OnGameLoaded.Broadcast(SlotName, true);
}
