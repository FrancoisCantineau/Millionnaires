#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewTalentsInventoryBridge.generated.h"

/**
 * PROJECT GLUE between CrewTalents and InventorySystem: number of slots of the bag of the player's crew member.
 * Disable this plugin: everybody has the same bag.
 */
UCLASS()
class CREWTALENTSINVENTORYBRIDGE_API UCrewTalentsInventoryBridge : public UWorldSubsystem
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
