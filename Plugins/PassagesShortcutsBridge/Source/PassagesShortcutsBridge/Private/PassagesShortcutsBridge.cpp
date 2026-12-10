#include "PassagesShortcutsBridge.h"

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
}

void UPassagesShortcutsBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UPassageSubsystem* PassageSubsystem = Collection.InitializeDependency<UPassageSubsystem>();
	UShortcutSubsystem* ShortcutSubsystem = Collection.InitializeDependency<UShortcutSubsystem>();
	Super::Initialize(Collection);

	Passages = PassageSubsystem;
	Shortcuts = ShortcutSubsystem;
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
	Passages.Reset();
	Shortcuts.Reset();
	Super::Deinitialize();
}

void UPassagesShortcutsBridge::HandlePassageChanged(APassageBase* Passage)
{
	UShortcutSubsystem* ShortcutSubsystem = Shortcuts.Get();
	if (bSyncing || !ShortcutSubsystem || !CanBecomeShortcut(Passage) || !Passage->LinkTag.IsValid() || !Passage->IsPassable())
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
	if (!PassageSubsystem || bSyncing)
	{
		return;
	}
	TGuardValue<bool> Guard(bSyncing, true);
	for (APassageBase* Passage : PassageSubsystem->GetPassages())
	{
		if (CanBecomeShortcut(Passage) && Passage->LinkTag == ShortcutTag && !Passage->IsPassable())
		{
			Passage->ForceOpen(false);
		}
	}
}

void UPassagesShortcutsBridge::SyncPassagesWithShortcuts()
{
	UPassageSubsystem* PassageSubsystem = Passages.Get();
	const UShortcutSubsystem* ShortcutSubsystem = Shortcuts.Get();
	if (!PassageSubsystem || !ShortcutSubsystem || bSyncing)
	{
		return;
	}
	TGuardValue<bool> Guard(bSyncing, true);
	for (APassageBase* Passage : PassageSubsystem->GetPassages())
	{
		if (CanBecomeShortcut(Passage) && Passage->LinkTag.IsValid() && !Passage->IsPassable()
			&& ShortcutSubsystem->IsShortcutUnlocked(Passage->LinkTag))
		{
			Passage->ForceOpen(true);
		}
	}
}
