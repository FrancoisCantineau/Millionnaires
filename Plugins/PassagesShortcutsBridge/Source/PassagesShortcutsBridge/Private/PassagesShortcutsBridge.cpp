#include "PassagesShortcutsBridge.h"

#include "Core/SaveFrameworkSubsystem.h"
#include "Modules/ModuleManager.h"
#include "PassageBase.h"
#include "PassageSubsystem.h"
#include "ShortcutSubsystem.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, PassagesShortcutsBridge)

namespace
{
	bool CanBecomeShortcut(const APassageBase* Passage)
	{
		const EPassageKind Kind = Passage ? Passage->GetPassageKind() : EPassageKind::Other;
		return Kind == EPassageKind::Hatch || Kind == EPassageKind::Chute;
	}

	/** Goes up and down, or shuts and opens, whatever the shortcut: can only be in the way of it. */
	bool CanBlockShortcut(const APassageBase* Passage)
	{
		const EPassageKind Kind = Passage ? Passage->GetPassageKind() : EPassageKind::Other;
		return Kind == EPassageKind::Elevator || Kind == EPassageKind::Bulkhead;
	}

	const FName SourceName(TEXT("Passages"));
}

void UPassagesShortcutsBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UPassageSubsystem* PassageSubsystem = Collection.InitializeDependency<UPassageSubsystem>();
	UShortcutSubsystem* ShortcutSubsystem = Collection.InitializeDependency<UShortcutSubsystem>();
	USaveFrameworkSubsystem* SaveSubsystem = Collection.InitializeDependency<USaveFrameworkSubsystem>();
	Super::Initialize(Collection);

	Passages = PassageSubsystem;
	Shortcuts = ShortcutSubsystem;
	Saves = SaveSubsystem;
	if (SaveSubsystem)
	{
		SaveSubsystem->OnGameLoaded.AddDynamic(this, &UPassagesShortcutsBridge::HandleGameLoaded);
	}
	if (PassageSubsystem)
	{
		PassageSubsystem->OnPassageChanged.AddDynamic(this, &UPassagesShortcutsBridge::HandlePassageChanged);
		PassageSubsystem->OnPassagesListChanged.AddDynamic(this, &UPassagesShortcutsBridge::SyncPassagesWithShortcuts);
		PassageSubsystem->OnPassagesRestored.AddDynamic(this, &UPassagesShortcutsBridge::SyncPassagesWithShortcuts);
	}
	if (ShortcutSubsystem)
	{
		ShortcutSubsystem->OnShortcutUnlocked.AddDynamic(this, &UPassagesShortcutsBridge::HandleShortcutUnlocked);
		ShortcutSubsystem->OnShortcutsRestored.AddDynamic(this, &UPassagesShortcutsBridge::SyncPassagesWithShortcuts);
	}
}

void UPassagesShortcutsBridge::Deinitialize()
{
	if (UPassageSubsystem* PassageSubsystem = Passages.Get())
	{
		PassageSubsystem->OnPassageChanged.RemoveDynamic(this, &UPassagesShortcutsBridge::HandlePassageChanged);
		PassageSubsystem->OnPassagesListChanged.RemoveDynamic(this, &UPassagesShortcutsBridge::SyncPassagesWithShortcuts);
		PassageSubsystem->OnPassagesRestored.RemoveDynamic(this, &UPassagesShortcutsBridge::SyncPassagesWithShortcuts);
	}
	if (UShortcutSubsystem* ShortcutSubsystem = Shortcuts.Get())
	{
		ShortcutSubsystem->OnShortcutUnlocked.RemoveDynamic(this, &UPassagesShortcutsBridge::HandleShortcutUnlocked);
		ShortcutSubsystem->OnShortcutsRestored.RemoveDynamic(this, &UPassagesShortcutsBridge::SyncPassagesWithShortcuts);
	}
	if (USaveFrameworkSubsystem* SaveSubsystem = Saves.Get())
	{
		SaveSubsystem->OnGameLoaded.RemoveDynamic(this, &UPassagesShortcutsBridge::HandleGameLoaded);
	}
	Passages.Reset();
	Shortcuts.Reset();
	Saves.Reset();
	Super::Deinitialize();
}

bool UPassagesShortcutsBridge::IsLoading() const
{
	const USaveFrameworkSubsystem* SaveSubsystem = Saves.Get();
	return SaveSubsystem && SaveSubsystem->IsLoading();
}

void UPassagesShortcutsBridge::HandleGameLoaded(const FString& /*SlotName*/, bool /*bSuccess*/)
{
	SyncPassagesWithShortcuts();
}

void UPassagesShortcutsBridge::RefreshBlocks()
{
	UPassageSubsystem* PassageSubsystem = Passages.Get();
	UShortcutSubsystem* ShortcutSubsystem = Shortcuts.Get();
	if (!PassageSubsystem || !ShortcutSubsystem)
	{
		return;
	}
	FGameplayTagContainer Now;
	for (const APassageBase* Passage : PassageSubsystem->GetPassages())
	{
		if (CanBlockShortcut(Passage) && Passage->LinkTag.IsValid() && !Passage->IsPassable()
			&& ShortcutSubsystem->IsShortcutUnlocked(Passage->LinkTag))
		{
			Now.AddTag(Passage->LinkTag);
		}
	}
	const FGameplayTagContainer Before = Blocked;
	Blocked = Now;
	for (const FGameplayTag& Tag : Before)
	{
		if (!Now.HasTagExact(Tag))
		{
			ShortcutSubsystem->SetShortcutBlocked(Tag, SourceName, false);
		}
	}
	for (const FGameplayTag& Tag : Now)
	{
		ShortcutSubsystem->SetShortcutBlocked(Tag, SourceName, true);
	}
}

void UPassagesShortcutsBridge::HandlePassageChanged(APassageBase* Passage)
{
	if (bSyncing || IsLoading())
	{
		return;
	}
	if (CanBlockShortcut(Passage) && Passage->LinkTag.IsValid())
	{
		RefreshBlocks();
		return;
	}
	UShortcutSubsystem* ShortcutSubsystem = Shortcuts.Get();
	if (!ShortcutSubsystem || !CanBecomeShortcut(Passage) || !Passage->LinkTag.IsValid() || !Passage->IsPassable())
	{
		return;
	}
	if (!ShortcutSubsystem->IsShortcutUnlocked(Passage->LinkTag))
	{
		ShortcutSubsystem->UnlockShortcut(Passage->LinkTag);
	}
}

void UPassagesShortcutsBridge::HandleShortcutUnlocked(FGameplayTag ShortcutTag)
{
	UPassageSubsystem* PassageSubsystem = Passages.Get();
	if (!PassageSubsystem || bSyncing || IsLoading())
	{
		return;
	}
	{
		TGuardValue<bool> Guard(bSyncing, true);
		for (APassageBase* Passage : PassageSubsystem->GetPassages())
		{
			if (Passage->LinkTag != ShortcutTag)
			{
				continue;
			}
			if (Passage->GetPassageKind() == EPassageKind::Elevator)
			{
				Passage->SetOutOfService(SourceName, false);
			}
			else if (CanBecomeShortcut(Passage) && !Passage->IsPassable())
			{
				Passage->ForceOpen(false);
			}
		}
	}
	RefreshBlocks();
}

void UPassagesShortcutsBridge::SyncPassagesWithShortcuts()
{
	UPassageSubsystem* PassageSubsystem = Passages.Get();
	const UShortcutSubsystem* ShortcutSubsystem = Shortcuts.Get();
	if (!PassageSubsystem || !ShortcutSubsystem || bSyncing || IsLoading())
	{
		return;
	}
	{
		TGuardValue<bool> Guard(bSyncing, true);
		for (APassageBase* Passage : PassageSubsystem->GetPassages())
		{
			if (!Passage->LinkTag.IsValid())
			{
				continue;
			}
			const bool bUnlocked = ShortcutSubsystem->IsShortcutUnlocked(Passage->LinkTag);
			if (Passage->GetPassageKind() == EPassageKind::Elevator)
			{
				Passage->SetOutOfService(SourceName, !bUnlocked);
			}
			else if (CanBecomeShortcut(Passage) && bUnlocked && !Passage->IsPassable())
			{
				Passage->ForceOpen(true);
			}
		}
	}
	RefreshBlocks();
}
