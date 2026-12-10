#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "DeckMapTypes.h"
#include "DispatchDeckMapBridge.generated.h"

class UDeckMapDefinition;

/**
 * PROJECT GLUE between Dispatch and DeckMap (marker source "Dispatch"):
 * - each open offer is a marker on its target zone (Kind Offer), each team out a marker on its
 *   zone with the crew names and the stage (Kind Team), each missing crew member a marker on the
 *   last zone where they were heard (Kind Crew);
 * - clicking such a marker, or a room that has offers, opens the Dispatch mission details
 *   (UDispatchUIManagerComponent of the local player controller) so the team is picked there.
 * Disable the plugin and the maps ignore the Dispatch.
 */
UCLASS()
class DISPATCHDECKMAPBRIDGE_API UDispatchDeckMapBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Opens the Dispatch details of a marker pushed by this bridge. False if not one of ours. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Map")
	bool OpenMarkerDetails(const FDeckMapMarker& Marker) const;

	/** Opens the first open offer whose target is in one of these zones. False if none. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Map")
	bool OpenOfferInZones(const FGameplayTagContainer& Zones) const;

	float RefreshInterval = 0.5f;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Refresh();

	UFUNCTION()
	void HandleMarkerClicked(const FDeckMapMarker& Marker);

	UFUNCTION()
	void HandleRoomClicked(UDeckMapDefinition* Map, const FDeckMapRoomRef& Room);

	FTimerHandle RefreshTimer;
};
