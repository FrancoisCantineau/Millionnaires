#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RepairPointsInventoryBridge.generated.h"

class UPrimaryDataAsset;

/**
 * PROJECT GLUE between RepairPoints and InventorySystem: the parts of a repair (FRepairPart::Item) are
 * item definitions, counted in all the inventories of the worker and taken from them.
 * Disable this plugin: repairs cost no part.
 */
UCLASS()
class REPAIRPOINTSINVENTORYBRIDGE_API URepairPointsInventoryBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	int32 CountParts(const AActor* Worker, UPrimaryDataAsset* Item) const;
	bool TakeParts(AActor* Worker, UPrimaryDataAsset* Item, int32 Count) const;

	/** The inventories may be on the pawn or on its player state. */
	static TArray<class UInventoryComponent*> GetInventories(const AActor* Worker);
};
