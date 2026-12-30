#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewTalentsZoneBridge.generated.h"

/**
 * PROJECT GLUE between CrewTalents and ZoneResources: the traits of the zone volume the player stands in are
 * the surroundings of the member they play.
 * Disable this plugin: talents that depend on the place only count in the expeditions of the Dispatch.
 */
UCLASS()
class CREWTALENTSZONEBRIDGE_API UCrewTalentsZoneBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Refresh();

	FTimerHandle RefreshTimer;
};
