#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "DeckMapPlayerRecoveryBridge.generated.h"

/**
 * Downed crew members on the deck maps (source "Crew"): a marker on each body, a route to the
 * nearest one (under the mission's own route), or to the closest infirmary bed while carrying
 * (over it: the wounded do not wait).
 */
UCLASS()
class DECKMAPPLAYERRECOVERYBRIDGE_API UDeckMapPlayerRecoveryBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Seconds between two refreshes. */
	float RefreshInterval = 0.5f;

	/** Route priorities (a mission is 50). */
	int32 BodyRoutePriority = 30;
	int32 BedRoutePriority = 60;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Refresh();

	FTimerHandle RefreshTimer;
};
