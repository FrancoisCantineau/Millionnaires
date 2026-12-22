#include "ShortcutSubsystem.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "StructUtils/InstancedStruct.h"
#include "Event/GameplayEventBus.h"
#include "NativeGameplayTags.h"
#include "Engine/GameInstance.h"

UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Shortcut_Unlocked, "Event.Shortcut.Unlocked", "A shortcut opened (its tag in AdditionalTags).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Shortcut_UnlockRequested, "Event.Shortcut.UnlockRequested", "Asks the shortcuts plugin to open the shortcuts listed in AdditionalTags.");

void UShortcutSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// The registry must exist before we register (subsystem init order is not guaranteed).
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	if (Bus)
	{
		UnlockRequestHandle = Bus->SubscribeNative(TAG_Event_Shortcut_UnlockRequested, this,
			[this](const FEventContext& Context) { HandleUnlockRequested(Context); });
	}

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("Shortcuts"), this);
	}
}

void UShortcutSubsystem::Deinitialize()
{
	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		Bus->Unsubscribe(TAG_Event_Shortcut_UnlockRequested, UnlockRequestHandle);
	}
	Super::Deinitialize();
}

void UShortcutSubsystem::HandleUnlockRequested(const FEventContext& Context)
{
	for (const FGameplayTag& Tag : Context.AdditionalTags)
	{
		UnlockShortcut(Tag);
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

	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		FEventContext Context;
		Context.EventTag = TAG_Event_Shortcut_Unlocked;
		Context.AdditionalTags.AddTag(ShortcutTag);
		Bus->Broadcast(TAG_Event_Shortcut_Unlocked, Context);
	}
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
