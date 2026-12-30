#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BagScreenConsumablesBridge.generated.h"

struct FBagEntry;

/** Adds "use" to the consumables of the bag (action Use). */
UCLASS()
class BAGSCREENCONSUMABLESBRIDGE_API UBagScreenConsumablesBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Describe(AActor& User, FBagEntry& Entry);
};
