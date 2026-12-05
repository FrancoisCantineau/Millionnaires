#include "ShortcutSubsystem.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "StructUtils/InstancedStruct.h"

void UShortcutSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// The registry must exist before we register (subsystem init order is not guaranteed).
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Super::Initialize(Collection);

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("Shortcuts"), this);
	}
}

bool UShortcutSubsystem::UnlockShortcut(FGameplayTag ShortcutTag)
{
	if (!ShortcutTag.IsValid() || Unlocked.HasTagExact(ShortcutTag))
	{
		return false;
	}
	Unlocked.AddTag(ShortcutTag);
	OnShortcutUnlocked.Broadcast(ShortcutTag);
	return true;
}

void UShortcutSubsystem::ResetAllShortcuts()
{
	Unlocked.Reset();
	OnShortcutsRestored.Broadcast();
}

FInstancedStruct UShortcutSubsystem::CaptureState_Implementation() const
{
	FShortcutSaveData Data;
	Data.UnlockedShortcuts = Unlocked;
	return FInstancedStruct::Make(Data);
}

void UShortcutSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FShortcutSaveData* Data = InState.GetPtr<FShortcutSaveData>())
	{
		Unlocked = Data->UnlockedShortcuts;
		OnShortcutsRestored.Broadcast();
	}
}
