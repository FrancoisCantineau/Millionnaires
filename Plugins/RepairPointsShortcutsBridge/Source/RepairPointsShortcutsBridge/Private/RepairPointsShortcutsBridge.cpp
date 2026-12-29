#include "RepairPointsShortcutsBridge.h"

#include "Core/GameplayEventContext.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "Modules/ModuleManager.h"
#include "RepairPointComponent.h"
#include "RepairPointsSubsystem.h"
#include "RepairPointsTags.h"
#include "ShortcutSubsystem.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, RepairPointsShortcutsBridge)

namespace RepairPointsShortcutsPrivate
{
	static const FName Source(TEXT("Shortcuts"));

	static bool IsShortcut(const FGameplayTag& Tag)
	{
		static const FGameplayTag Root = FGameplayTag::RequestGameplayTag(TEXT("Shortcut"), /*ErrorIfNotFound*/ false);
		return Tag.IsValid() && Root.IsValid() && Tag.MatchesTag(Root);
	}
}

using namespace RepairPointsShortcutsPrivate;

bool URepairPointsShortcutsBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void URepairPointsShortcutsBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UShortcutSubsystem* Shortcuts = UShortcutSubsystem::Get(&InWorld))
	{
		Shortcuts->OnShortcutUnlocked.AddDynamic(this, &URepairPointsShortcutsBridge::HandleShortcutUnlocked);
		Shortcuts->OnShortcutsRestored.AddDynamic(this, &URepairPointsShortcutsBridge::RefreshAll);
		BoundShortcuts = Shortcuts;
	}
	if (URepairPointsSubsystem* Points = InWorld.GetSubsystem<URepairPointsSubsystem>())
	{
		RegisteredHandle = Points->OnPointRegistered.AddUObject(this, &URepairPointsShortcutsBridge::HandlePointRegistered);
		RepairedHandle = Points->OnPointRepaired.AddUObject(this, &URepairPointsShortcutsBridge::HandlePointRepaired);
	}
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(&InWorld))
	{
		StartedHandle = Bus->SubscribeNative(RepairPointsTags::Event_Repair_Started, this,
			[this](const FEventContext& Context) { HandleRepairStarted(Context); });
	}
	RefreshAll();
}

void URepairPointsShortcutsBridge::Deinitialize()
{
	if (UShortcutSubsystem* Shortcuts = BoundShortcuts.Get())
	{
		Shortcuts->OnShortcutUnlocked.RemoveDynamic(this, &URepairPointsShortcutsBridge::HandleShortcutUnlocked);
		Shortcuts->OnShortcutsRestored.RemoveDynamic(this, &URepairPointsShortcutsBridge::RefreshAll);
	}
	if (URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this))
	{
		Points->OnPointRegistered.Remove(RegisteredHandle);
		Points->OnPointRepaired.Remove(RepairedHandle);
	}
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		Bus->Unsubscribe(RepairPointsTags::Event_Repair_Started, StartedHandle);
	}
	BoundShortcuts.Reset();
	Super::Deinitialize();
}

void URepairPointsShortcutsBridge::HandleShortcutUnlocked(FGameplayTag ShortcutTag)
{
	// Only its own points: one repaired for another shortcut, still waiting for the rest, must stay so.
	if (const URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this))
	{
		for (URepairPointComponent* Point : Points->GetPoints())
		{
			if (Point->RepairTag == ShortcutTag)
			{
				RefreshPoint(Point);
			}
		}
	}
}

void URepairPointsShortcutsBridge::RefreshAll()
{
	if (const URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this))
	{
		for (URepairPointComponent* Point : Points->GetPoints())
		{
			RefreshPoint(Point);
		}
	}
}

void URepairPointsShortcutsBridge::HandlePointRegistered(URepairPointComponent* Point)
{
	RefreshPoint(Point);
}

void URepairPointsShortcutsBridge::RefreshPoint(URepairPointComponent* Point) const
{
	const UShortcutSubsystem* Shortcuts = BoundShortcuts.Get();
	if (Shortcuts && Point && IsShortcut(Point->RepairTag))
	{
		Point->SetNeeded(Source, !Shortcuts->IsShortcutUnlocked(Point->RepairTag));
	}
}

void URepairPointsShortcutsBridge::HandlePointRepaired(URepairPointComponent* Point, AActor* Worker)
{
	UShortcutSubsystem* Shortcuts = BoundShortcuts.Get();
	const URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this);
	if (!Shortcuts || !Points || !Point || !IsShortcut(Point->RepairTag))
	{
		return;
	}
	for (const URepairPointComponent* Other : Points->GetPoints())
	{
		if (Other != Point && Other->RepairTag == Point->RepairTag && Other->IsBroken())
		{
			return;
		}
	}
	Shortcuts->UnlockShortcut(Point->RepairTag, Point->GetOwner(), Worker);
}

void URepairPointsShortcutsBridge::HandleRepairStarted(const FEventContext& Context)
{
	if (UShortcutSubsystem* Shortcuts = BoundShortcuts.Get())
	{
		for (const FGameplayTag& Tag : Context.AdditionalTags)
		{
			if (IsShortcut(Tag))
			{
				Shortcuts->SpotShortcut(Tag);
			}
		}
	}
}
