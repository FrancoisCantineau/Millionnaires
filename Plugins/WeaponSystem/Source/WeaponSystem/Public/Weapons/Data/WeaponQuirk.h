#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WeaponQuirk.generated.h"

class UWeaponData;

/** Multipliers on the numbers of one weapon (1 = unchanged). Quirks add up by multiplication. */
USTRUCT(BlueprintType)
struct WEAPONSYSTEM_API FWeaponStatMods
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	float Damage = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	float Spread = 1.f;

	/** Attacks per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0.05"))
	float Rate = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	float Recoil = 1.f;

	/** Loudness and reach of the noise creatures hear. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	float Noise = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	float Wear = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	float JamChance = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0.05"))
	float ReloadTime = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0.05"))
	float Magazine = 1.f;

	void Combine(const FWeaponStatMods& Other);
};

/**
 * What makes one found weapon different from the next: a bent sight, a sawn-off barrel, a silencer made of
 * felt. Rolled when the weapon is found, kept with it (FWeaponState). Works for any weapon data, so a
 * roguelike can multiply its weapons with a handful of these.
 */
UCLASS(BlueprintType)
class WEAPONSYSTEM_API UWeaponQuirk : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Added to the weapon's name: "Revolver (bent sight)". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quirk")
	FText DisplayName;

	/** Chance among the quirks that fit the weapon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quirk", meta = (ClampMin = "0"))
	float Weight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quirk")
	bool bForMelee = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quirk")
	bool bForRanged = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quirk")
	FWeaponStatMods Mods;

	bool Fits(const UWeaponData* Data) const;

	/** One of Quirks that fits Data, by weight. Null if none does. */
	static UWeaponQuirk* Roll(const TArray<TObjectPtr<UWeaponQuirk>>& Quirks, const UWeaponData* Data, FRandomStream& Random);
};
