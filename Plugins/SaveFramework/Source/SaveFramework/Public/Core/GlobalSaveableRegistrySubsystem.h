#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "StructUtils/InstancedStruct.h"
#include "GlobalSaveableRegistrySubsystem.generated.h"

/**
 * Registry for session-long systems that need persistence but aren't tied
 * to a placed actor with a GUID — a quest manager, an economy system, a
 * procedural map generator's result. Unlike USaveableRegistrySubsystem
 * (actors, which load/unload), entries here are expected to live for the
 * whole session — register once (e.g. in Initialize()), never unregister.
 *
 * Reuses ISaveable — a "global saveable" and an actor's saveable state are
 * the same contract (CaptureState/RestoreState), just keyed differently:
 * an actor is identified by FGuid (from SaveGuidComponent), a global
 * system by a unique FName chosen at registration.
 */
UCLASS()
class SAVEFRAMEWORK_API UGlobalSaveableRegistrySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Object must implement ISaveable, or it will be silently skipped by SaveGame()/LoadGame(). Key must be unique project-wide. */
	UFUNCTION(BlueprintCallable, Category = "Save")
	void RegisterGlobalSaveable(FName Key, UObject* Object);
	UFUNCTION(BlueprintCallable, Category = "Save")
	void UnregisterGlobalSaveable(FName Key);

	const TMap<FName, TWeakObjectPtr<UObject>>& GetRegistered() const { return Registered; }

	/**
	 * State for a key that is not registered yet (LoadGame ran before the object existed, or a level
	 * travel carried it over). It is applied the moment that key registers, then forgotten.
	 * A state already pending for the key is replaced.
	 */
	void SetPendingState(FName Key, const FInstancedStruct& State);

	/** Drops the pending state of one key (it belongs to something that is gone for good). */
	void RemovePendingState(FName Key) { Pending.Remove(Key); }

	/** Drops every pending state (new game). */
	void ClearPendingStates() { Pending.Reset(); }

	const TMap<FName, FInstancedStruct>& GetPendingStates() const { return Pending; }

	bool HasPendingState(FName Key) const { return Pending.Contains(Key); }

private:
	TMap<FName, TWeakObjectPtr<UObject>> Registered;

	TMap<FName, FInstancedStruct> Pending;
};
