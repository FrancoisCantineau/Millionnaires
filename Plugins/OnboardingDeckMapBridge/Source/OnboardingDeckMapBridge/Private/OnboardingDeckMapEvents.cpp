#include "OnboardingDeckMapEvents.h"

#include "DeckMapSubsystem.h"
#include "DeckMapTypes.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"

namespace OnboardingDeckMapTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_DeckMap_RoomClicked, "Event.DeckMap.RoomClicked", "A room was clicked on a ship map (Name = room id, AdditionalTags = zones).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_DeckMap_MarkerClicked, "Event.DeckMap.MarkerClicked", "A marker was clicked on a ship map (Name = marker id).");
}

bool UOnboardingDeckMapEvents::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UOnboardingDeckMapEvents::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UDeckMapSubsystem* Map = UDeckMapSubsystem::Get(&InWorld))
	{
		Map->OnMarkerClicked.AddDynamic(this, &UOnboardingDeckMapEvents::HandleMarkerClicked);
		Map->OnRoomClicked.AddDynamic(this, &UOnboardingDeckMapEvents::HandleRoomClicked);
	}
}

void UOnboardingDeckMapEvents::Deinitialize()
{
	if (UDeckMapSubsystem* Map = UDeckMapSubsystem::Get(GetWorld()))
	{
		Map->OnMarkerClicked.RemoveDynamic(this, &UOnboardingDeckMapEvents::HandleMarkerClicked);
		Map->OnRoomClicked.RemoveDynamic(this, &UOnboardingDeckMapEvents::HandleRoomClicked);
	}
	Super::Deinitialize();
}

void UOnboardingDeckMapEvents::HandleMarkerClicked(const FDeckMapMarker& Marker)
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		Bus->PublishEventWithDetails(OnboardingDeckMapTags::Event_DeckMap_MarkerClicked, nullptr, FGameplayTagContainer(), 0.f, Marker.Id);
	}
}

void UOnboardingDeckMapEvents::HandleRoomClicked(UDeckMapDefinition* Map, const FDeckMapRoomRef& Room)
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		Bus->PublishEventWithDetails(OnboardingDeckMapTags::Event_DeckMap_RoomClicked, nullptr, Room.Zones, 0.f, Room.RoomId);
	}
}
