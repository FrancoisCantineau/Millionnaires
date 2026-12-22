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

void USaveFrameworkSubsystem::SaveGame(const FString& SlotName)
{
	USaveableRegistrySubsystem* Registry = GetGameInstance() ? GetGameInstance()->GetSubsystem<USaveableRegistrySubsystem>() : nullptr;
	USaveFrameworkWorldState* WorldState = GetGameInstance() ? GetGameInstance()->GetSubsystem<USaveFrameworkWorldState>() : nullptr;
	if (!Registry || !WorldState)
	{
		OnGameSaved.Broadcast(SlotName, false);
		return;
	}

	// Start from whatever is already on disk (if anything), so an
	// unloaded actor doesn't lose its last known custom state just
	// because we can't recapture it right now.
	USaveFrameworkSaveGame* SaveGameObject = nullptr;
	if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		SaveGameObject = Cast<USaveFrameworkSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	}
	if (!SaveGameObject)
	{
		SaveGameObject = Cast<USaveFrameworkSaveGame>(UGameplayStatics::CreateSaveGameObject(USaveFrameworkSaveGame::StaticClass()));
	}
	if (!SaveGameObject)
	{
		OnGameSaved.Broadcast(SlotName, false);
		return;
	}
	SaveGameObject->SaveVersion = CurrentSaveVersion;
	SaveGameObject->GameVersion = GameVersion;
	SaveGameObject->SavedAtUtc = FDateTime::UtcNow();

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

	const bool bSaved = UGameplayStatics::SaveGameToSlot(SaveGameObject, SlotName, 0);
	UE_LOG(LogSaveFramework, Log, TEXT("SaveFramework: saved slot '%s' (%d actors, %d systems) %s."), *SlotName,
		SaveGameObject->Records.Num(), SaveGameObject->GlobalRecords.Num(), bSaved ? TEXT("OK") : TEXT("FAILED"));
	OnGameSaved.Broadcast(SlotName, bSaved);
}

bool USaveFrameworkSubsystem::DoesSaveExist(const FString& SlotName) const
{
	return UGameplayStatics::DoesSaveGameExist(SlotName, 0);
}

void USaveFrameworkSubsystem::DeleteSave(const FString& SlotName)
{
	if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		UGameplayStatics::DeleteGameInSlot(SlotName, 0);
	}
	if (UGlobalSaveableRegistrySubsystem* GlobalRegistry = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGlobalSaveableRegistrySubsystem>() : nullptr)
	{
		GlobalRegistry->ClearPendingStates();
	}
}

void USaveFrameworkSubsystem::LoadGame(const FString& SlotName)
{
	if (!UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		OnGameLoaded.Broadcast(SlotName, false);
		return;
	}

	USaveFrameworkSaveGame* SaveGameObject = Cast<USaveFrameworkSaveGame>(
		UGameplayStatics::LoadGameFromSlot(SlotName, 0));

	if (!SaveGameObject)
	{
		OnGameLoaded.Broadcast(SlotName, false);
		return;
	}

	if (SaveGameObject->SaveVersion > CurrentSaveVersion)
	{
		UE_LOG(LogSaveFramework, Error, TEXT("SaveFramework: slot '%s' was written by a newer version (%d > %d), not loaded."),
			*SlotName, SaveGameObject->SaveVersion, CurrentSaveVersion);
		OnGameLoaded.Broadcast(SlotName, false);
		return;
	}
	if (SaveGameObject->SaveVersion < CurrentSaveVersion)
	{
		UE_LOG(LogSaveFramework, Log, TEXT("SaveFramework: migrating slot '%s' from version %d."), *SlotName, SaveGameObject->SaveVersion);
		OnMigrateSave.Broadcast(SaveGameObject, SaveGameObject->SaveVersion);
		SaveGameObject->SaveVersion = CurrentSaveVersion;
	}

	USaveableRegistrySubsystem* Registry = GetGameInstance() ? GetGameInstance()->GetSubsystem<USaveableRegistrySubsystem>() : nullptr;
	USaveFrameworkWorldState* WorldState = GetGameInstance() ? GetGameInstance()->GetSubsystem<USaveFrameworkWorldState>() : nullptr;
	if (!Registry || !WorldState)
	{
		OnGameLoaded.Broadcast(SlotName, false);
		return;
	}

	TGuardValue<bool> LoadingGuard(bIsLoading, true);

	for (const auto& Pair : SaveGameObject->Records)
	{
		const FGuid& Id = Pair.Key;
		const FSaveFrameworkRecord& Record = Pair.Value;

		USaveGuidComponent* LoadedComp = Registry->FindByGuid(Id);

		if (LoadedComp)
		{
			// Actor exists right now: apply immediately.
			LoadedComp->ApplyTransform(Record.Transform);
			LoadedComp->ApplyActive(Record.bActive);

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

	UE_LOG(LogSaveFramework, Log, TEXT("SaveFramework: loaded slot '%s'."), *SlotName);
	OnGameLoaded.Broadcast(SlotName, true);
}
