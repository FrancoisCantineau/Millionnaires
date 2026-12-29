#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ISaveable.h"
#include "Weapons/Struct/WeaponState.h"
#include "WeaponSaveComponent.generated.h"

/** The weapons one character carries. */
USTRUCT()
struct WEAPONSAVEBRIDGE_API FCarriedWeaponsSaveData
{
	GENERATED_BODY()

	/** The one in hand first. */
	UPROPERTY()
	TArray<FWeaponState> Weapons;

	UPROPERTY()
	bool bInHand = false;
};

/**
 * Add it to a character with a Weapons Manager and a Persistent Actor component (SaveFramework): the weapons
 * it carries are saved with it, each with its wear, repair ceiling, rounds, jam and quirks. Works for the
 * player, a crew member, a body. Added by itself to every persistent actor with a Weapons Manager.
 * Weapons lying on the floor: UWeaponPickupSaveSubsystem.
 */
UCLASS(ClassGroup = (Weapons), meta = (BlueprintSpawnableComponent, DisplayName = "Weapon Save"))
class WEAPONSAVEBRIDGE_API UWeaponSaveComponent : public UActorComponent, public ISaveable
{
	GENERATED_BODY()

public:
	UWeaponSaveComponent();

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;
};
