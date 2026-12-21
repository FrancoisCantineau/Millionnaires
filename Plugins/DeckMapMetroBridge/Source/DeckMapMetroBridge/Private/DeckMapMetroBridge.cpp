#include "DeckMapMetroBridge.h"

#include "DeckMapSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "MetroNetworkSubsystem.h"
#include "Modules/ModuleManager.h"
#include "Text/GameTextSettings.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, DeckMapMetroBridge)

#define LOCTEXT_NAMESPACE "DeckMapMetroBridge"

namespace DeckMapMetroPrivate
{
	static const FName SourceName(TEXT("Metro"));

	static FText StateText(EMetroStationState State)
	{
		switch (State)
		{
		case EMetroStationState::Open: return GameText::Get(TEXT("DeckMapMetro.State.Open"), LOCTEXT("Open", "Metro: in service"));
		case EMetroStationState::Dark: return GameText::Get(TEXT("DeckMapMetro.State.Dark"), LOCTEXT("Dark", "Metro: no power"));
		case EMetroStationState::Dormant: return GameText::Get(TEXT("DeckMapMetro.State.Dormant"), LOCTEXT("Dormant", "Metro: out of service, restart at the console"));
		default: return GameText::Get(TEXT("DeckMapMetro.State.Closed"), LOCTEXT("Closed", "Metro: closed"));
		}
	}

	static FLinearColor StateColor(EMetroStationState State)
	{
		switch (State)
		{
		case EMetroStationState::Open: return FLinearColor(0.35f, 0.85f, 1.f);
		case EMetroStationState::Dark: return FLinearColor(0.35f, 0.35f, 0.4f);
		case EMetroStationState::Dormant: return FLinearColor(1.f, 0.7f, 0.2f);
		default: return FLinearColor(0.8f, 0.4f, 0.3f);
		}
	}
}

bool UDeckMapMetroBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UDeckMapMetroBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UGameInstance* GI = InWorld.GetGameInstance();
	if (UMetroNetworkSubsystem* Metro = GI ? GI->GetSubsystem<UMetroNetworkSubsystem>() : nullptr)
	{
		Metro->OnNetworkChanged.AddDynamic(this, &UDeckMapMetroBridge::Refresh);
		BoundMetro = Metro;
	}
	Refresh();
}

void UDeckMapMetroBridge::Deinitialize()
{
	if (UMetroNetworkSubsystem* Metro = BoundMetro.Get())
	{
		Metro->OnNetworkChanged.RemoveDynamic(this, &UDeckMapMetroBridge::Refresh);
	}
	BoundMetro.Reset();
	Super::Deinitialize();
}

void UDeckMapMetroBridge::Refresh()
{
	using namespace DeckMapMetroPrivate;

	const UMetroNetworkSubsystem* Metro = BoundMetro.Get();
	UDeckMapSubsystem* Maps = GetWorld() ? GetWorld()->GetSubsystem<UDeckMapSubsystem>() : nullptr;
	if (!Metro || !Maps || !Metro->GetNetwork())
	{
		return;
	}

	TArray<FDeckMapMarker> Markers;
	TMap<FName, FName> RoomOfStation;
	for (const FMetroStationStatus& Station : Metro->GetStations())
	{
		RoomOfStation.Add(Station.Id, Station.MapRoomId);

		FDeckMapMarker Marker;
		Marker.Id = FName(*FString::Printf(TEXT("Station.%s"), *Station.Id.ToString()));
		Marker.Kind = TEXT("Info");
		Marker.Anchor.RoomId = Station.MapRoomId;
		Marker.Anchor.Zone = Station.Zone;
		Marker.Label = Station.Name;
		Marker.Detail = StateText(Station.State);
		Marker.Glyph = TEXT("M");
		Marker.Color = StateColor(Station.State);
		Marker.Priority = 1;
		Marker.Payload = Station.Id.ToString();
		Markers.Add(Marker);
	}

	for (const FMetroTrainStatus& Train : Metro->GetTrains())
	{
		if (!Train.bBrokenDown)
		{
			continue;
		}
		FMetroSegmentStatus Segment;
		const bool bOnSegment = Metro->GetSegmentStatus(Train.BrokenOnSegment, Segment);

		FFormatNamedArguments Args;
		Args.Add(TEXT("Train"), Train.Name);
		Args.Add(TEXT("A"), bOnSegment ? Metro->GetStationName(Segment.StationA) : FText::GetEmpty());
		Args.Add(TEXT("B"), bOnSegment ? Metro->GetStationName(Segment.StationB) : FText::GetEmpty());

		FDeckMapMarker Marker;
		Marker.Id = FName(*FString::Printf(TEXT("Train.%s"), *Train.Id.ToString()));
		Marker.Kind = TEXT("Danger");
		if (bOnSegment)
		{
			const FName* Room = RoomOfStation.Find(Segment.StationA);
			Marker.Anchor.RoomId = Room ? *Room : NAME_None;
			Marker.Anchor.Zone = Segment.Zone;
		}
		Marker.Label = FText::Format(GameText::Get(TEXT("DeckMapMetro.Train.Label"), LOCTEXT("TrainLabel", "{Train}: broken down")), Args);
		Marker.Detail = FText::Format(GameText::Get(TEXT("DeckMapMetro.Train.Detail"), LOCTEXT("TrainDetail", "Stopped between {A} and {B}")), Args);
		Marker.Glyph = TEXT("!");
		Marker.bPulse = true;
		Marker.Priority = 5;
		Marker.Payload = Train.Id.ToString();
		Markers.Add(Marker);
	}
	Maps->SetMarkers(SourceName, Markers);

	// Tracks drive the plan's links of the same id.
	for (const FMetroSegmentStatus& Segment : Metro->GetSegments())
	{
		const bool bBlocked = !Segment.IsOpen();
		if (Maps->IsLinkBlocked(Segment.Id) != bBlocked)
		{
			Maps->SetLinkBlocked(Segment.Id, bBlocked);
		}
	}
}

#undef LOCTEXT_NAMESPACE
