#include "DispatchDeckMapBridge.h"

#include "DeckMapSubsystem.h"
#include "Dispatch/Agents/DispatchAgentProfile.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "Dispatch/UI/DispatchUIManagerComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "DispatchDeckMapBridge"

namespace
{
	const FName SourceName(TEXT("Dispatch"));
	const TCHAR* OfferPrefix = TEXT("offer:");
	const TCHAR* MissionPrefix = TEXT("mission:");

	FText StageText(EDispatchMissionState State)
	{
		switch (State)
		{
		case EDispatchMissionState::Accepted:
		case EDispatchMissionState::Traveling: return GameText::Get(TEXT("DispatchDeckMap.Traveling"), LOCTEXT("Traveling", "on the way"));
		case EDispatchMissionState::Working: return GameText::Get(TEXT("DispatchDeckMap.Working"), LOCTEXT("Working", "on site"));
		case EDispatchMissionState::Returning: return GameText::Get(TEXT("DispatchDeckMap.Returning"), LOCTEXT("Returning", "coming back"));
		default: return FText::GetEmpty();
		}
	}

	UDispatchUIManagerComponent* FindDispatchUI(const UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		if (!PC)
		{
			return nullptr;
		}
		if (UDispatchUIManagerComponent* UI = PC->FindComponentByClass<UDispatchUIManagerComponent>())
		{
			return UI;
		}
		APawn* Pawn = PC->GetPawn();
		return Pawn ? Pawn->FindComponentByClass<UDispatchUIManagerComponent>() : nullptr;
	}
}

bool UDispatchDeckMapBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UDispatchDeckMapBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UDeckMapSubsystem* Maps = InWorld.GetSubsystem<UDeckMapSubsystem>())
	{
		Maps->OnMarkerClicked.AddDynamic(this, &UDispatchDeckMapBridge::HandleMarkerClicked);
		Maps->OnRoomClicked.AddDynamic(this, &UDispatchDeckMapBridge::HandleRoomClicked);
	}
	InWorld.GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &UDispatchDeckMapBridge::Refresh), RefreshInterval, true, 0.2f);
}

void UDispatchDeckMapBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
		if (UDeckMapSubsystem* Maps = World->GetSubsystem<UDeckMapSubsystem>())
		{
			Maps->OnMarkerClicked.RemoveDynamic(this, &UDispatchDeckMapBridge::HandleMarkerClicked);
			Maps->OnRoomClicked.RemoveDynamic(this, &UDispatchDeckMapBridge::HandleRoomClicked);
		}
	}
	Super::Deinitialize();
}

void UDispatchDeckMapBridge::Refresh()
{
	UWorld* World = GetWorld();
	UDeckMapSubsystem* Maps = World ? World->GetSubsystem<UDeckMapSubsystem>() : nullptr;
	const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this);
	if (!Maps)
	{
		return;
	}
	if (!Dispatch)
	{
		Maps->ClearMarkers(SourceName);
		return;
	}

	TArray<FDeckMapMarker> Markers;

	for (const FDispatchMissionOffer& Offer : Dispatch->GetOffers())
	{
		if (!Offer.target.Zone.IsValid())
		{
			continue;
		}
		FDeckMapMarker& Marker = Markers.AddDefaulted_GetRef();
		Marker.Id = FName(*Offer.offerId.ToString());
		Marker.Kind = TEXT("Offer");
		Marker.Glyph = TEXT("?");
		Marker.Label = Offer.definition ? Offer.definition->title : GameText::Get(TEXT("DispatchDeckMap.Offer"), LOCTEXT("Offer", "Mission"));
		Marker.Detail = FText::Format(GameText::Get(TEXT("DispatchDeckMap.OfferDetail"), LOCTEXT("OfferDetail", "{0} - {1} s left")),
			Offer.target.ZoneName.IsEmpty() ? FText::FromString(Offer.target.Zone.ToString()) : Offer.target.ZoneName,
			FText::AsNumber(FMath::CeilToInt(Offer.timeRemainingSec)));
		Marker.Anchor.Zone = Offer.target.Zone;
		Marker.Priority = Offer.bRequestedByPlayer ? 45 : 30;
		Marker.bPulse = true;
		Marker.Payload = FString(OfferPrefix) + Offer.offerId.ToString();
	}

	for (const FDispatchActiveMission& Mission : Dispatch->GetActiveMissions())
	{
		if (!Mission.target.Zone.IsValid() || Mission.state == EDispatchMissionState::Completed
			|| Mission.state == EDispatchMissionState::Failed || Mission.state == EDispatchMissionState::Aborted)
		{
			continue;
		}
		TArray<FString> Names;
		for (const FName& AgentId : Mission.agentIds)
		{
			Names.Add(Dispatch->GetAgentDisplayName(AgentId).ToString());
		}
		FDeckMapMarker& Marker = Markers.AddDefaulted_GetRef();
		Marker.Id = FName(*Mission.missionId.ToString());
		Marker.Kind = TEXT("Team");
		Marker.Glyph = FString::FromInt(FMath::Max(1, Mission.agentIds.Num()));
		Marker.Label = FText::FromString(FString::Join(Names, TEXT(", ")));
		Marker.Detail = FText::Format(LOCTEXT("TeamDetail", "{0} - {1} ({2} %)"),
			Mission.definition ? Mission.definition->title : FText::GetEmpty(),
			StageText(Mission.state),
			FText::AsNumber(FMath::RoundToInt(Mission.stageProgress01 * 100.f)));
		Marker.Anchor.Zone = Mission.target.Zone;
		Marker.Priority = 40;
		Marker.Payload = FString(MissionPrefix) + Mission.missionId.ToString();
	}

	for (const FDispatchAgentState& Agent : Dispatch->GetMissingAgents())
	{
		if (!Agent.LastKnownZone.IsValid())
		{
			continue;
		}
		FDeckMapMarker& Marker = Markers.AddDefaulted_GetRef();
		Marker.Id = Agent.AgentId;
		Marker.Kind = TEXT("Crew");
		Marker.Glyph = TEXT("+");
		Marker.Label = Dispatch->GetAgentDisplayName(Agent.AgentId);
		Marker.Detail = GameText::Get(TEXT("DispatchDeckMap.Missing"), LOCTEXT("Missing", "Missing - last signal here"));
		Marker.Anchor.Zone = Agent.LastKnownZone;
		Marker.Priority = 35;
		Marker.bPulse = true;
	}

	Maps->SetMarkers(SourceName, Markers);
}

bool UDispatchDeckMapBridge::OpenMarkerDetails(const FDeckMapMarker& Marker) const
{
	if (Marker.Source != SourceName)
	{
		return false;
	}
	UDispatchUIManagerComponent* UI = FindDispatchUI(GetWorld());
	FGuid Id;
	if (Marker.Payload.StartsWith(OfferPrefix) && FGuid::Parse(Marker.Payload.RightChop(FCString::Strlen(OfferPrefix)), Id))
	{
		if (UI)
		{
			UI->OpenMissionDetailsForOffer(Id);
		}
		return UI != nullptr;
	}
	if (Marker.Payload.StartsWith(MissionPrefix) && FGuid::Parse(Marker.Payload.RightChop(FCString::Strlen(MissionPrefix)), Id))
	{
		if (UI)
		{
			UI->OpenMissionDetailsForMission(Id);
		}
		return UI != nullptr;
	}
	return false;
}

bool UDispatchDeckMapBridge::OpenOfferInZones(const FGameplayTagContainer& Zones) const
{
	const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this);
	UDispatchUIManagerComponent* UI = FindDispatchUI(GetWorld());
	if (!Dispatch || !UI || Zones.Num() == 0)
	{
		return false;
	}
	for (const FDispatchMissionOffer& Offer : Dispatch->GetOffers())
	{
		for (const FGameplayTag& Zone : Zones)
		{
			if (Offer.target.Zone.IsValid() && (Offer.target.Zone.MatchesTag(Zone) || Zone.MatchesTag(Offer.target.Zone)))
			{
				UI->OpenMissionDetailsForOffer(Offer.offerId);
				return true;
			}
		}
	}
	return false;
}

void UDispatchDeckMapBridge::HandleMarkerClicked(const FDeckMapMarker& Marker)
{
	OpenMarkerDetails(Marker);
}

void UDispatchDeckMapBridge::HandleRoomClicked(UDeckMapDefinition* Map, const FDeckMapRoomRef& Room)
{
	OpenOfferInZones(Room.Zones);
}

#undef LOCTEXT_NAMESPACE
