#include "DispatchMetroBridge.h"

#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Core/DispatchTags.h"
#include "Engine/GameInstance.h"
#include "MetroNetworkSubsystem.h"
#include "MetroTags.h"
#include "Modules/ModuleManager.h"
#include "Text/GameTextSettings.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, DispatchMetroBridge)

#define LOCTEXT_NAMESPACE "DispatchMetroBridge"

namespace DispatchMetroPrivate
{
	static const FName SourceName(TEXT("Metro"));
}

void UDispatchMetroBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UDispatchSubsystem* Dispatch = Collection.InitializeDependency<UDispatchSubsystem>();
	UMetroNetworkSubsystem* Metro = Collection.InitializeDependency<UMetroNetworkSubsystem>();
	Super::Initialize(Collection);

	if (Dispatch)
	{
		Dispatch->OnMissionStateChanged.AddDynamic(this, &UDispatchMetroBridge::HandleMissionStateChanged);
		BoundDispatch = Dispatch;
	}
	if (Metro)
	{
		Metro->OnNetworkChanged.AddDynamic(this, &UDispatchMetroBridge::Refresh);
		Metro->OnAnnouncement.AddDynamic(this, &UDispatchMetroBridge::HandleAnnouncement);
		BoundMetro = Metro;
	}
	Refresh();
}

void UDispatchMetroBridge::Deinitialize()
{
	if (UDispatchSubsystem* Dispatch = BoundDispatch.Get())
	{
		Dispatch->OnMissionStateChanged.RemoveDynamic(this, &UDispatchMetroBridge::HandleMissionStateChanged);
		Dispatch->ClearTravelTimeMultipliers(DispatchMetroPrivate::SourceName);
	}
	if (UMetroNetworkSubsystem* Metro = BoundMetro.Get())
	{
		Metro->OnNetworkChanged.RemoveDynamic(this, &UDispatchMetroBridge::Refresh);
		Metro->OnAnnouncement.RemoveDynamic(this, &UDispatchMetroBridge::HandleAnnouncement);
	}
	BoundDispatch.Reset();
	BoundMetro.Reset();
	Super::Deinitialize();
}

void UDispatchMetroBridge::Refresh()
{
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	const UMetroNetworkSubsystem* Metro = BoundMetro.Get();
	if (!Dispatch || !Metro)
	{
		return;
	}

	ServedZones.Reset();
	Dispatch->ClearTravelTimeMultipliers(DispatchMetroPrivate::SourceName);
	if (HomeStation.IsNone() || !Metro->IsStationOpen(HomeStation))
	{
		return;
	}
	for (const FMetroStationStatus& Station : Metro->GetStations())
	{
		if (Station.Id == HomeStation || !Station.Zone.IsValid() || !Station.IsOpen())
		{
			continue;
		}
		const FMetroRoute Route = Metro->FindRoute(HomeStation, Station.Id);
		if (Route.bFound)
		{
			ServedZones.Add(Station.Zone, Station.Id);
			Dispatch->SetTravelTimeMultiplier(DispatchMetroPrivate::SourceName, Station.Zone, TravelTimeMultiplier);
		}
	}
}

void UDispatchMetroBridge::HandleAnnouncement(const FMetroAnnouncement& Announcement)
{
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	if (!Dispatch || !bLogAnnouncements || Announcement.Text.IsEmpty() || Announcement.Kind == MetroTags::Metro_Announcement_Arrival)
	{
		return;
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("Text"), Announcement.Text);
	Dispatch->AddLog(FGuid(), NAME_None, FText::Format(GameText::Get(TEXT("DispatchMetro.Log"), LOCTEXT("Log", "Metro: {Text}")), Args), DispatchTags::Log_System);
}

void UDispatchMetroBridge::HandleMissionStateChanged(const FGuid& MissionId, EDispatchMissionState NewState)
{
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	const UMetroNetworkSubsystem* Metro = BoundMetro.Get();
	FDispatchActiveMission Mission;
	if (!Dispatch || !Metro || NewState != EDispatchMissionState::Traveling || !Dispatch->TryGetActiveMission(MissionId, Mission)
		|| !Mission.target.Zone.IsValid() || Mission.activeAgentIds.Num() == 0)
	{
		return;
	}

	// The most specific served zone that reaches the target.
	const FName* Station = nullptr;
	int32 BestDepth = -1;
	for (const TPair<FGameplayTag, FName>& Entry : ServedZones)
	{
		const int32 Depth = Entry.Key.GetGameplayTagParents().Num();
		if (Mission.target.Zone.MatchesTag(Entry.Key) && Depth > BestDepth)
		{
			BestDepth = Depth;
			Station = &Entry.Value;
		}
	}
	// A shorter way than the metro (a shortcut): they do not take it.
	if (!Station || Dispatch->GetTravelTimeMultiplier(Mission.target.Zone) < TravelTimeMultiplier - 0.01f)
	{
		return;
	}
	const FName Speaker = Mission.activeAgentIds[0];
	FFormatNamedArguments Args;
	Args.Add(TEXT("Agent"), Dispatch->GetAgentDisplayName(Speaker));
	Args.Add(TEXT("Station"), Metro->GetStationName(*Station));
	Dispatch->AddLog(MissionId, Speaker, FText::Format(GameText::Get(TEXT("DispatchMetro.Radio.Ride"),
		LOCTEXT("Ride", "{Agent}: We're taking the metro to {Station}.")), Args), DispatchTags::Log_Radio);
}

#undef LOCTEXT_NAMESPACE
