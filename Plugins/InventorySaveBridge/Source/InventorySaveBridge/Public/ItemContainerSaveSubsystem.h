#pragma once

#include "CoreMinimal.h"
#include "InventorySaveComponent.h"
#include "Runtime/WorldActorsSaveSubsystem.h"
#include "ItemContainerSaveSubsystem.generated.h"

USTRUCT()
struct INVENTORYSAVEBRIDGE_API FItemContainerSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	FSavedInventory Contents;

	UPROPERTY()
	bool bLocked = false;
};

/** Saves the contents and the lock of every AItemContainer placed in the levels (record "ItemContainers"). */
UCLASS()
class INVENTORYSAVEBRIDGE_API UItemContainerSaveSubsystem : public UWorldActorsSaveSubsystem
{
	GENERATED_BODY()

public:
	UItemContainerSaveSubsystem();

protected:
	virtual FInstancedStruct CaptureActor(const AActor& Actor) const override;
	virtual void RestoreActor(AActor& Actor, const FInstancedStruct& State) override;
};
