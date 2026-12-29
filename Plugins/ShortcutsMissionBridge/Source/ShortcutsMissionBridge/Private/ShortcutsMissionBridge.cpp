#include "ShortcutsMissionBridge.h"

#include "Engine/World.h"
#include "MissionDefinition.h"
#include "Modules/ModuleManager.h"
#include "ShortcutNetworkDefinition.h"
#include "ShortcutSubsystem.h"
#include "Text/GameTextSettings.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, ShortcutsMissionBridge)

#define LOCTEXT_NAMESPACE "ShortcutsMissionBridge"

namespace ShortcutsMissionPrivate
{
	static const FName NoteSource(TEXT("Shortcuts"));
}

bool UShortcutsMissionBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UShortcutsMissionBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UMissionRunSubsystem* Missions = InWorld.GetSubsystem<UMissionRunSubsystem>())
	{
		Missions->OnOffersChanged.AddDynamic(this, &UShortcutsMissionBridge::Refresh);
		Missions->OnMissionStateChanged.AddDynamic(this, &UShortcutsMissionBridge::HandleMissionStateChanged);
	}
	if (UShortcutSubsystem* Shortcuts = UShortcutSubsystem::Get(&InWorld))
	{
		Shortcuts->OnShortcutsChanged.AddDynamic(this, &UShortcutsMissionBridge::Refresh);
		BoundShortcuts = Shortcuts;
	}
	Refresh();
}

void UShortcutsMissionBridge::Deinitialize()
{
	const UWorld* World = GetWorld();
	if (UMissionRunSubsystem* Missions = World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr)
	{
		Missions->OnOffersChanged.RemoveDynamic(this, &UShortcutsMissionBridge::Refresh);
		Missions->OnMissionStateChanged.RemoveDynamic(this, &UShortcutsMissionBridge::HandleMissionStateChanged);
	}
	if (UShortcutSubsystem* Shortcuts = BoundShortcuts.Get())
	{
		Shortcuts->OnShortcutsChanged.RemoveDynamic(this, &UShortcutsMissionBridge::Refresh);
	}
	BoundShortcuts.Reset();
	Super::Deinitialize();
}

void UShortcutsMissionBridge::HandleMissionStateChanged(UMissionDefinition* /*Mission*/, EMissionRunState /*NewState*/)
{
	Refresh();
}

void UShortcutsMissionBridge::Refresh()
{
	const UWorld* World = GetWorld();
	UMissionRunSubsystem* Missions = World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr;
	const UShortcutSubsystem* Shortcuts = BoundShortcuts.Get();
	if (!Missions || !Shortcuts)
	{
		return;
	}
	TArray<UMissionDefinition*> OnBoard = Missions->GetOfferedMissions();
	if (Missions->IsMissionRunning())
	{
		OnBoard.Add(Missions->GetActiveMission());
	}
	for (const TWeakObjectPtr<UMissionDefinition>& Old : Noted)
	{
		if (Old.IsValid() && !OnBoard.Contains(Old.Get()))
		{
			Missions->SetMissionNote(Old.Get(), ShortcutsMissionPrivate::NoteSource, FText::GetEmpty(), {});
		}
	}
	Noted.Reset();
	for (UMissionDefinition* Mission : OnBoard)
	{
		if (Mission)
		{
			// Once the player is out, the note is on the HUD too: the distance from the control room would be wrong there.
			const bool bHowFar = Mission != Missions->GetActiveMission() || Missions->GetState() == EMissionRunState::Ready;
			Missions->SetMissionNote(Mission, ShortcutsMissionPrivate::NoteSource, FText::GetEmpty(), DescribeWay(*Shortcuts, Mission->LinkedZone, bHowFar));
			Noted.Add(Mission);
		}
	}
}

TArray<FText> UShortcutsMissionBridge::DescribeWay(const UShortcutSubsystem& Shortcuts, FGameplayTag Zone, bool bHowFar) const
{
	TArray<FText> Lines;
	const UShortcutNetworkDefinition* Network = Shortcuts.GetNetwork();
	const FShortcutTravel Way = Network && Zone.IsValid() ? Shortcuts.GetTravel(Network->HomeZone, Zone) : FShortcutTravel();
	if (!Way.bFound)
	{
		return Lines;
	}
	if (!bHowFar)
	{
		// Only the shortcuts, below.
	}
	else if (Way.Minutes < 4.f)
	{
		Lines.Add(GameText::Get(TEXT("ShortcutsMission.Near"), LOCTEXT("Near", "WAY: CLOSE BY.")));
	}
	else if (Way.Minutes < 8.f)
	{
		Lines.Add(GameText::Get(TEXT("ShortcutsMission.Far"), LOCTEXT("Far", "WAY: A FEW DECKS AWAY.")));
	}
	else
	{
		Lines.Add(GameText::Get(TEXT("ShortcutsMission.VeryFar"), LOCTEXT("VeryFar", "WAY: THE OTHER END OF THE SHIP.")));
	}

	FGameplayTag Useful;
	float Saved = 0.f;
	if (Way.Shortcuts.Num() > 0)
	{
		Lines.Add(FText::Format(GameText::Get(TEXT("ShortcutsMission.Through"), LOCTEXT("Through", "SHORTEST THROUGH: {0}.")),
			Shortcuts.GetShortcutName(Way.Shortcuts[0])));
	}
	if (Shortcuts.FindUsefulShut(Network->HomeZone, Zone, Useful, Saved) && Saved >= 1.f)
	{
		const FShortcutDef* Def = Network->FindShortcut(Useful);
		Lines.Add(FText::Format(GameText::Get(TEXT("ShortcutsMission.Shut"), LOCTEXT("Shut", "WOULD BE SHORTER IF OPEN: {0}. {1}")),
			Shortcuts.GetShortcutName(Useful), Def ? Def->Hint : FText::GetEmpty()));
	}
	return Lines;
}

#undef LOCTEXT_NAMESPACE
