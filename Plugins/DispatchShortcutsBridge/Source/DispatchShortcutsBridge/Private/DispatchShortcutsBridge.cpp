#include "DispatchShortcutsBridge.h"

#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Core/DispatchTags.h"
#include "Modules/ModuleManager.h"
#include "ShortcutNetworkDefinition.h"
#include "ShortcutSubsystem.h"
#include "Text/GameTextSettings.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, DispatchShortcutsBridge)

#define LOCTEXT_NAMESPACE "DispatchShortcutsBridge"

namespace DispatchShortcutsPrivate
{
	static const FName SourceName(TEXT("Shortcuts"));
}

void UDispatchShortcutsBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UDispatchSubsystem* Dispatch = Collection.InitializeDependency<UDispatchSubsystem>();
	UShortcutSubsystem* Shortcuts = Collection.InitializeDependency<UShortcutSubsystem>();
	Super::Initialize(Collection);

	if (Dispatch)
	{
		Dispatch->OnMissionStateChanged.AddDynamic(this, &UDispatchShortcutsBridge::HandleMissionStateChanged);
		Dispatch->OnMissionFinished.AddDynamic(this, &UDispatchShortcutsBridge::HandleMissionFinished);
		BoundDispatch = Dispatch;
	}
	if (Shortcuts)
	{
		Shortcuts->OnShortcutsChanged.AddDynamic(this, &UDispatchShortcutsBridge::Refresh);
		Shortcuts->OnShortcutUnlocked.AddDynamic(this, &UDispatchShortcutsBridge::HandleShortcutUnlocked);
		BoundShortcuts = Shortcuts;
	}
	Refresh();
}

void UDispatchShortcutsBridge::Deinitialize()
{
	if (UDispatchSubsystem* Dispatch = BoundDispatch.Get())
	{
		Dispatch->OnMissionStateChanged.RemoveDynamic(this, &UDispatchShortcutsBridge::HandleMissionStateChanged);
		Dispatch->OnMissionFinished.RemoveDynamic(this, &UDispatchShortcutsBridge::HandleMissionFinished);
		Dispatch->ClearTravelTimeMultipliers(DispatchShortcutsPrivate::SourceName);
	}
	if (UShortcutSubsystem* Shortcuts = BoundShortcuts.Get())
	{
		Shortcuts->OnShortcutsChanged.RemoveDynamic(this, &UDispatchShortcutsBridge::Refresh);
		Shortcuts->OnShortcutUnlocked.RemoveDynamic(this, &UDispatchShortcutsBridge::HandleShortcutUnlocked);
	}
	BoundDispatch.Reset();
	BoundShortcuts.Reset();
	Super::Deinitialize();
}

void UDispatchShortcutsBridge::Refresh()
{
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	const UShortcutSubsystem* Shortcuts = BoundShortcuts.Get();
	const UShortcutNetworkDefinition* Network = Shortcuts ? Shortcuts->GetNetwork() : nullptr;
	if (!Dispatch || !Network)
	{
		return;
	}
	Dispatch->ClearTravelTimeMultipliers(DispatchShortcutsPrivate::SourceName);
	const float Lowest = FMath::Clamp(MinTravelMultiplier, 0.05f, 0.99f);
	for (const FGameplayTag& Zone : Network->GetZones())
	{
		// Just under 1 without a gain: a parent zone that gained must not speak for this one.
		Dispatch->SetTravelTimeMultiplier(DispatchShortcutsPrivate::SourceName, Zone,
			FMath::Clamp(Shortcuts->GetRoundTripRatio(Zone, /*bForCrew*/ true), Lowest, 0.999f));
	}
}

void UDispatchShortcutsBridge::HandleShortcutUnlocked(FGameplayTag ShortcutTag)
{
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	const UShortcutSubsystem* Shortcuts = BoundShortcuts.Get();
	const UShortcutNetworkDefinition* Network = Shortcuts ? Shortcuts->GetNetwork() : nullptr;
	const FShortcutDef* Def = Network ? Network->FindShortcut(ShortcutTag) : nullptr;
	if (!Dispatch || !Def || !Def->bCrewUsesIt)
	{
		return;
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Shortcut"), Shortcuts->GetShortcutName(ShortcutTag));
	Dispatch->AddLog(FGuid(), NAME_None, FText::Format(GameText::Get(TEXT("DispatchShortcuts.Log.Open"),
		LOCTEXT("LogOpen", "{Shortcut}: open. The teams will go through it.")), Args), DispatchTags::Log_System);
}

void UDispatchShortcutsBridge::HandleMissionStateChanged(const FGuid& MissionId, EDispatchMissionState NewState)
{
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	const UShortcutSubsystem* Shortcuts = BoundShortcuts.Get();
	const UShortcutNetworkDefinition* Network = Shortcuts ? Shortcuts->GetNetwork() : nullptr;
	FDispatchActiveMission Mission;
	if (!Dispatch || !Network || NewState != EDispatchMissionState::Traveling || !Dispatch->TryGetActiveMission(MissionId, Mission)
		|| !Mission.target.Zone.IsValid() || Mission.activeAgentIds.Num() == 0)
	{
		return;
	}
	const FShortcutTravel Way = Shortcuts->GetTravel(Network->HomeZone, Mission.target.Zone, /*bForCrew*/ true);
	if (!Way.bFound || Way.Shortcuts.Num() == 0
		// The metro is faster: they do not walk.
		|| Dispatch->GetTravelTimeMultiplier(Mission.target.Zone) < Shortcuts->GetRoundTripRatio(Mission.target.Zone, true) - 0.01f)
	{
		return;
	}
	const FName Speaker = Mission.activeAgentIds[0];
	FFormatNamedArguments Args;
	Args.Add(TEXT("Agent"), Dispatch->GetAgentDisplayName(Speaker));
	Args.Add(TEXT("Shortcut"), Shortcuts->GetShortcutName(Way.Shortcuts[0]));
	Dispatch->AddLog(MissionId, Speaker, FText::Format(GameText::Get(TEXT("DispatchShortcuts.Radio.Way"),
		LOCTEXT("Way", "{Agent}: We're cutting through. {Shortcut}.")), Args), DispatchTags::Log_Radio);
}

void UDispatchShortcutsBridge::HandleMissionFinished(const FDispatchMissionReport& Report)
{
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	UShortcutSubsystem* Shortcuts = BoundShortcuts.Get();
	const UShortcutNetworkDefinition* Network = Shortcuts ? Shortcuts->GetNetwork() : nullptr;
	if (!Dispatch || !Network || Report.Outcome != EDispatchMissionOutcome::Success || Report.AgentIds.Num() == 0
		|| FMath::FRand() >= PointOutChance)
	{
		return;
	}
	const FGameplayTag Zone = Network->FindNode(Report.Target.Zone);
	const FShortcutDef* Found = Zone.IsValid() ? Network->Shortcuts.FindByPredicate([&](const FShortcutDef& Def)
	{
		return Def.bCrewUsesIt && (Def.FromZone == Zone || Def.ToZone == Zone) && Shortcuts->GetShortcutState(Def.Tag) == EShortcutState::Unknown;
	}) : nullptr;
	if (!Found)
	{
		return;
	}
	Shortcuts->SpotShortcut(Found->Tag);
	const FName Speaker = Report.AgentIds[0];
	FFormatNamedArguments Args;
	Args.Add(TEXT("Agent"), Dispatch->GetAgentDisplayName(Speaker));
	Args.Add(TEXT("Shortcut"), Shortcuts->GetShortcutName(Found->Tag));
	Args.Add(TEXT("Hint"), Found->Hint);
	Dispatch->AddLog(Report.MissionId, Speaker, FText::Format(GameText::Get(TEXT("DispatchShortcuts.Radio.Found"),
		LOCTEXT("Found", "{Agent}: We saw a way through. {Shortcut}. {Hint}")), Args), DispatchTags::Log_Radio);
}

#undef LOCTEXT_NAMESPACE
