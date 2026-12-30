#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BagScreenItemsBridge.generated.h"

struct FBagEntry;

/** Adds "put down" to the items of the bag (actions Drop and DropAll), last. */
UCLASS()
class BAGSCREENITEMSBRIDGE_API UBagScreenItemsBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Describe(AActor& User, FBagEntry& Entry);
};
