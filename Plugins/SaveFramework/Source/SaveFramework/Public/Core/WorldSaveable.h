#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"

class UGlobalSaveableRegistrySubsystem;
class UWorldSubsystem;

/**
 * Puts a world subsystem implementing ISaveable in the save for as long as its level is open. Keep one
 * as a member, call Start in OnWorldBeginPlay and Stop in Deinitialize:
 * - registered one tick after the level began play, which applies whatever a load or the previous
 *   level left for this key;
 * - when the level is left, its state waits in the registry for the next level.
 * The name must be unique project-wide.
 */
class SAVEFRAMEWORK_API FWorldSaveable
{
public:
	void Start(UWorldSubsystem& InOwner, FName InKey);
	void Stop();

private:
	UGlobalSaveableRegistrySubsystem* GetRegistry() const;
	void HandleWorldTearDown(UWorld* World);

	TWeakObjectPtr<UWorldSubsystem> Owner;
	FName Key;
	FDelegateHandle TearDownHandle;
};
