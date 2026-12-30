#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BagScreenWeaponsBridge.generated.h"

struct FBagEntry;

/** The weapons carried, first in the bag (actions Equip, Stow, Unload, Drop), and the exchange of a weapon left in
 *  the bag for the one in hand (action Exchange). */
UCLASS()
class BAGSCREENWEAPONSBRIDGE_API UBagScreenWeaponsBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Gather(AActor& User, TArray<FBagEntry>& Entries);
	void Describe(AActor& User, FBagEntry& Entry);
};
