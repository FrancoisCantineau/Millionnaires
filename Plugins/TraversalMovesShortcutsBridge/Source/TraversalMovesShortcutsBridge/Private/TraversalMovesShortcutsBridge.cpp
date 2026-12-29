#include "TraversalMovesShortcutsBridge.h"

#include "Modules/ModuleManager.h"
#include "ShortcutComponent.h"
#include "ShortcutSubsystem.h"
#include "TraversalLadderVolume.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, TraversalMovesShortcutsBridge)

void UTraversalMovesShortcutsBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UShortcutSubsystem* Shortcuts = Collection.InitializeDependency<UShortcutSubsystem>();
	Super::Initialize(Collection);
	if (Shortcuts)
	{
		// Fired by each placed shortcut when it starts, opens or shuts.
		ChangedHandle = Shortcuts->OnPlacedShortcutChanged.AddUObject(this, &UTraversalMovesShortcutsBridge::HandlePlacedChanged);
		BoundShortcuts = Shortcuts;
	}
}

void UTraversalMovesShortcutsBridge::Deinitialize()
{
	if (UShortcutSubsystem* Shortcuts = BoundShortcuts.Get())
	{
		Shortcuts->OnPlacedShortcutChanged.Remove(ChangedHandle);
	}
	BoundShortcuts.Reset();
	Super::Deinitialize();
}

void UTraversalMovesShortcutsBridge::HandlePlacedChanged(UShortcutComponent* Component)
{
	if (!Component)
	{
		return;
	}
	for (AActor* Linked : Component->LinkedActors)
	{
		if (ATraversalLadderVolume* Ladder = Cast<ATraversalLadderVolume>(Linked))
		{
			Ladder->SetLadderEnabled(Component->IsUnlocked());
		}
	}
}
