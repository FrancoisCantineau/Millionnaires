#pragma once

#include "CoreMinimal.h"
#include "ItemFragment.h"
#include "Weapons/Struct/WeaponState.h"
#include "WeaponItemFragment.generated.h"

class UItemDefinition;
class UWeaponData;
class UWeaponQuirk;

/**
 * Makes an item a weapon: found in a locker, on a body or on the floor like any item, it goes in the hands of
 * a character with a Weapon Item Receiver, already worn, with a few rounds and sometimes a quirk. Every find
 * is different, from one item asset.
 */
UCLASS(meta = (DisplayName = "Weapon"))
class INVENTORYWEAPONS_API UWeaponItemFragment : public UItemFragment
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UWeaponData> WeaponData = nullptr;

	/** Condition of a found weapon, 0 (broken) to 1 (new): picked between the two. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0", ClampMax = "1"))
	FVector2D ConditionRange = FVector2D(0.3, 0.8);

	/** Rounds left in the magazine of a found weapon, in share of the magazine: picked between the two. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0", ClampMax = "1"))
	FVector2D MagazineRange = FVector2D(0.0, 0.5);

	/** Chance to have one of Quirks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0", ClampMax = "1"))
	float QuirkChance = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TArray<TObjectPtr<UWeaponQuirk>> Quirks;

	/** The rounds of this weapon as an item: what unloading it gives back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TSoftObjectPtr<UItemDefinition> AmmoItem;

	/** A weapon as it is found: condition, rounds and quirk rolled with Random. */
	static FWeaponState RollFound(const UItemDefinition* Item, FRandomStream& Random);

	/** A weapon of this item in a known condition, empty (taken from a store). */
	static FWeaponState MakeState(const UItemDefinition* Item, float Condition);

	static const UWeaponItemFragment* Find(const UItemDefinition* Item);
};
