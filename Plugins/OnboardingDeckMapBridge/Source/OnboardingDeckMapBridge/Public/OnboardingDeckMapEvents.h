#pragma once

#include "CoreMinimal.h"
#include "DeckMapTypes.h"
#include "NativeGameplayTags.h"
#include "Subsystems/WorldSubsystem.h"
#include "OnboardingDeckMapEvents.generated.h"

class UDeckMapDefinition;

/**
 * Bus contract added by this bridge (the map itself does not publish):
 *  - Event.DeckMap.RoomClicked    Name = room id, AdditionalTags = the room's zones
 *  - Event.DeckMap.MarkerClicked  Name = marker id, AdditionalTags = none
 */
namespace OnboardingDeckMapTags
{
	ONBOARDINGDECKMAPBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_DeckMap_RoomClicked);
	ONBOARDINGDECKMAPBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_DeckMap_MarkerClicked);
}

/** Publishes the map's clicks on the event bus, so a lesson can see that the player used the map. */
UCLASS()
class ONBOARDINGDECKMAPBRIDGE_API UOnboardingDeckMapEvents : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void HandleMarkerClicked(const FDeckMapMarker& Marker);

	UFUNCTION()
	void HandleRoomClicked(UDeckMapDefinition* Map, const FDeckMapRoomRef& Room);
};
