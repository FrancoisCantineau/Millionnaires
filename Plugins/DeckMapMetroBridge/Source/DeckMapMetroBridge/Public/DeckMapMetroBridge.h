#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "DeckMapMetroBridge.generated.h"

class UMetroNetworkSubsystem;

/**
 * PROJECT GLUE between the metro network and DeckMap:
 * - one pin per station, on the room of the plan that shows it (station MapRoomId): "M", coloured
 *   by state (in service, no power, to restart, closed), the state as detail;
 * - one danger pin per broken train, on the station before the track it stopped on;
 * - a track whose id is a link of the plan blocks that link while it is not open (locked,
 *   damaged, cut): routes drawn on the map go around, on foot.
 * Texts: game texts DeckMapMetro.State.Open / Dark / Dormant / Closed, DeckMapMetro.Train.Label
 * ({Train}), DeckMapMetro.Train.Detail ({A}, {B}); English defaults.
 */
UCLASS()
class DECKMAPMETROBRIDGE_API UDeckMapMetroBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void Refresh();

	TWeakObjectPtr<UMetroNetworkSubsystem> BoundMetro;
};
