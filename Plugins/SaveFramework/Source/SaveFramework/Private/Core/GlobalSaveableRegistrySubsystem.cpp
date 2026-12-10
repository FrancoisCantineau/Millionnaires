#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "SaveFrameworkLog.h"
#include "Core/ISaveable.h"

void UGlobalSaveableRegistrySubsystem::RegisterGlobalSaveable(FName Key, UObject* Object)
{
	if (Key.IsNone() || !Object)
	{
		return;
	}

	if (!Object->Implements<USaveable>())
	{
		UE_LOG(LogSaveFramework, Warning, TEXT("SaveFramework: %s registered as a global saveable under key '%s' but doesn't implement ISaveable — it will be skipped by SaveGame()/LoadGame()."), *Object->GetName(), *Key.ToString());
	}

	if (Registered.Contains(Key))
	{
		UE_LOG(LogSaveFramework, Warning, TEXT("SaveFramework: global saveable key '%s' registered twice — the previous entry is being replaced. Keys must be unique."), *Key.ToString());
	}

	Registered.Add(Key, Object);

	// Late registration: a load (or a level travel) left a state waiting for this key.
	FInstancedStruct State;
	if (Pending.RemoveAndCopyValue(Key, State) && Object->Implements<USaveable>())
	{
		UE_LOG(LogSaveFramework, Log, TEXT("SaveFramework: applying pending state to late global saveable '%s'."), *Key.ToString());
		ISaveable::Execute_RestoreState(Object, State);
	}
}

void UGlobalSaveableRegistrySubsystem::SetPendingState(FName Key, const FInstancedStruct& State)
{
	if (!Key.IsNone())
	{
		Pending.Add(Key, State);
	}
}

void UGlobalSaveableRegistrySubsystem::UnregisterGlobalSaveable(FName Key)
{
	Registered.Remove(Key);
}
