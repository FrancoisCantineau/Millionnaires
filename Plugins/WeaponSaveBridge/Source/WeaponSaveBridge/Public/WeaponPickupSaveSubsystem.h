#pragma once

#include "CoreMinimal.h"
#include "Runtime/WorldActorsSaveSubsystem.h"
#include "Weapons/Struct/WeaponState.h"
#include "WeaponPickupSaveSubsystem.generated.h"

USTRUCT()
struct WEAPONSAVEBRIDGE_API FWeaponPickupSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	FWeaponState Weapon;
};

/**
 * Saves the weapons lying around (record "WeaponPickups"): the ones taken do not come back, the
 * ones dropped are where they fell, with their wear, rounds and quirks.
 */
UCLASS()
class WEAPONSAVEBRIDGE_API UWeaponPickupSaveSubsystem : public UWorldActorsSaveSubsystem
{
	GENERATED_BODY()

public:
	UWeaponPickupSaveSubsystem();

protected:
	virtual FInstancedStruct CaptureActor(const AActor& Actor) const override;
	virtual void RestoreActor(AActor& Actor, const FInstancedStruct& State) override;
};
