#include "ApexCreatureMetroBridge.h"

#include "ApexCreatureSettings.h"
#include "ApexCreatureSubsystem.h"
#include "MetroNetworkSubsystem.h"
#include "MetroTags.h"
#include "MetroTypes.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "ApexCreatureMetroBridge"

namespace ApexCreatureMetroBridgePrivate
{
	const FName Source(TEXT("Metro"));
}

void UApexCreatureMetroBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UApexCreatureSubsystem* Subsystem = Collection.InitializeDependency<UApexCreatureSubsystem>();
	UMetroNetworkSubsystem* Network = Collection.InitializeDependency<UMetroNetworkSubsystem>();
	Super::Initialize(Collection);
	Apex = Subsystem;
	Metro = Network;
	if (!Subsystem || !Network)
	{
		return;
	}
	MovedHandle = Subsystem->OnMovedNative.AddUObject(this, &UApexCreatureMetroBridge::HandleMoved);
	Network->OnNetworkChanged.AddDynamic(this, &UApexCreatureMetroBridge::HandleNetworkChanged);
	HandleNetworkChanged();
}

void UApexCreatureMetroBridge::Deinitialize()
{
	if (UApexCreatureSubsystem* Subsystem = Apex.Get())
	{
		Subsystem->OnMovedNative.Remove(MovedHandle);
		Subsystem->SetExtraLinks(ApexCreatureMetroBridgePrivate::Source, {});
	}
	if (UMetroNetworkSubsystem* Network = Metro.Get())
	{
		Network->OnNetworkChanged.RemoveDynamic(this, &UApexCreatureMetroBridge::HandleNetworkChanged);
	}
	Apex.Reset();
	Metro.Reset();
	Super::Deinitialize();
}

void UApexCreatureMetroBridge::HandleNetworkChanged()
{
	UApexCreatureSubsystem* Subsystem = Apex.Get();
	const UMetroNetworkSubsystem* Network = Metro.Get();
	if (!Subsystem || !Network)
	{
		return;
	}
	TMap<FName, FGameplayTag> StationZones;
	for (const FMetroStationStatus& Station : Network->GetStations())
	{
		StationZones.Add(Station.Id, Station.Zone);
	}
	TArray<FApexZoneLink> Links;
	for (const FMetroSegmentStatus& Segment : Network->GetSegments())
	{
		if (Segment.IsOpen())
		{
			FApexZoneLink Link;
			Link.A = StationZones.FindRef(Segment.StationA);
			Link.B = StationZones.FindRef(Segment.StationB);
			if (Link.IsValidLink())
			{
				Links.Add(Link);
			}
		}
	}
	Subsystem->SetExtraLinks(ApexCreatureMetroBridgePrivate::Source, Links);
}

void UApexCreatureMetroBridge::HandleMoved(const FGameplayTag& From, const FGameplayTag& To, FName LinkSource)
{
	const UApexCreatureSubsystem* Subsystem = Apex.Get();
	UMetroNetworkSubsystem* Network = Metro.Get();
	if (!Subsystem || !Network || LinkSource != ApexCreatureMetroBridgePrivate::Source)
	{
		return;
	}
	FMetroAnnouncement Announcement;
	for (const FMetroStationStatus& Station : Network->GetStations())
	{
		if (Station.Zone == From || Station.Zone == To)
		{
			Announcement.Stations.Add(Station.Id);
		}
	}
	if (Announcement.Stations.Num() == 0)
	{
		return; // empty would mean the whole network
	}
	FFormatNamedArguments Args;
	Args.Add(TEXT("From"), Subsystem->GetZoneDisplayName(From));
	Args.Add(TEXT("To"), Subsystem->GetZoneDisplayName(To));
	Announcement.Text = FText::Format(GameText::Get(TEXT("ApexCreatureMetro.Surge"),
		LOCTEXT("Surge", "Attention. Abnormal voltage on the rail towards {To}. Please stand back from the platform edge.")), Args);
	Announcement.Kind = MetroTags::Metro_Announcement_Incident;
	Network->Announce(Announcement);
}

#undef LOCTEXT_NAMESPACE
