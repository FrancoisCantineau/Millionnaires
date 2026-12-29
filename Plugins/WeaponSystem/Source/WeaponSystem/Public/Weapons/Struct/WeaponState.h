#pragma once

#include "CoreMinimal.h"
#include "WeaponState.generated.h"

class AWeaponBase;
class UWeaponData;
class UWeaponQuirk;

/**
 * Everything that makes one weapon that one: which it is, how worn, what is left in it, its quirks. A weapon
 * is captured to it and rebuilt from it (AWeaponBase::CaptureState / ApplyState): saves, a weapon dropped on
 * the floor, handed to someone or stored elsewhere. Soft references: it can be saved as is.
 */
USTRUCT(BlueprintType)
struct WEAPONSYSTEM_API FWeaponState
{
	GENERATED_BODY()

	/** Weapon built from data alone (ADataWeapon). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Weapon")
	TSoftObjectPtr<UWeaponData> Data;

	/** Weapon Blueprint, for weapons that are one. Wins over Data. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Weapon")
	TSoftClassPtr<AWeaponBase> WeaponClass;

	/** Durability left, 0 to 1 of the maximum. Negative = as authored. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Weapon")
	float Condition = -1.f;

	/** What makeshift repairs can still bring it back to, 0 to 1 (UWeaponDurabilityComponent::PatchUp). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Weapon")
	float RepairCeiling = 1.f;

	/** Rounds in the magazine. Negative = as authored. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Weapon")
	int32 Magazine = -1;

	/** Rounds in the weapon's own reserve. Negative = as authored. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Weapon")
	int32 Reserve = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Weapon")
	bool bJammed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Weapon")
	TArray<TSoftObjectPtr<UWeaponQuirk>> Quirks;

	/** Free asset the weapon came from (an item definition...), for the plugin that gave it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Weapon")
	TSoftObjectPtr<UObject> Origin;

	bool IsValid() const { return !Data.IsNull() || !WeaponClass.IsNull(); }
};
