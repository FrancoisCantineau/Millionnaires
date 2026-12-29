#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WeaponDurabilityComponent.generated.h"

class USoundBase;

/** Readable state of a weapon, for the HUD, loot descriptions and later the Dispatch. */
UENUM(BlueprintType)
enum class EWeaponCondition : uint8
{
	Good,
	Worn,
	Damaged,
	Broken
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWeaponDurabilityChanged, float, Current, float, Max);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWeaponJammed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWeaponBroken);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWeaponJamCleared);

/**
 * Durability of a weapon. Add it to a weapon Blueprint to opt in; weapons without it work as before.
 * AWeaponBase::PerformAttack asks TryUse() before each attack:
 * - broken weapon: the attack does not happen (BrokenSound),
 * - worn weapon: it can jam. A jammed weapon stays jammed (each trigger pull only clicks) until
 *   ClearJam() (AWeaponBase::RequestReload does it: the reload key clears a jam), which takes
 *   JamClearTime seconds (OnJamCleared at the end),
 * - otherwise the attack happens and the weapon wears by WearPerAttack.
 * A worn weapon is also less precise: AWeaponBase multiplies the spread by GetSpreadMultiplier().
 * Repair() at the control room workbench, with spare parts, etc. Makeshift repairs (PatchUp) lower what the
 * next ones can bring it back to (RepairCeiling), until an Overhaul with real parts: a weapon ages.
 */
UCLASS(ClassGroup = (Weapon), meta = (BlueprintSpawnableComponent))
class WEAPONSYSTEM_API UWeaponDurabilityComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeaponDurabilityComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability", meta = (ClampMin = "1"))
	float MaxDurability = 100.f;

	/** Starting durability. Found weapons can start worn (randomize in the loot Blueprint with SetDurability). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability", meta = (ClampMin = "0"))
	float CurrentDurability = 100.f;

	/** Lost per attack (shot, swing). A wrench loses little, a makeshift gun a lot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability", meta = (ClampMin = "0"))
	float WearPerAttack = 1.f;

	/** Under this fraction of durability the weapon can jam. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability|Jam", meta = (ClampMin = "0", ClampMax = "1"))
	float JamThreshold = 0.3f;

	/** Jam chance per attack when almost broken; grows from 0 at JamThreshold to this near 0 durability. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability|Jam", meta = (ClampMin = "0", ClampMax = "1"))
	float MaxJamChance = 0.25f;

	/** Seconds to clear a jam (ClearJam). 0 = instant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability|Jam", meta = (ClampMin = "0"))
	float JamClearTime = 1.2f;

	/** Spread multiplier of a weapon about to break (1 when new, grows as it wears). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability|Accuracy", meta = (ClampMin = "1"))
	float MaxSpreadMultiplier = 2.f;

	/** Share of the damage left when about to break (a blunt blade); 1 = no loss. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability|Damage", meta = (ClampMin = "0", ClampMax = "1"))
	float WornDamageShare = 1.f;

	/** Share of the damage a broken weapon still does. 0 = a broken weapon does not attack at all. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability|Damage", meta = (ClampMin = "0", ClampMax = "1"))
	float BrokenDamageShare = 0.f;

	/** What Repair and PatchUp can bring the weapon back to, 0 to 1 of the maximum. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability|Repair", meta = (ClampMin = "0", ClampMax = "1"))
	float RepairCeiling = 1.f;

	/** Lost by the ceiling at each PatchUp, and the lowest it can go. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability|Repair", meta = (ClampMin = "0", ClampMax = "1"))
	float CeilingLossPerPatch = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability|Repair", meta = (ClampMin = "0", ClampMax = "1"))
	float MinRepairCeiling = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability|Sound")
	TObjectPtr<USoundBase> JamSound = nullptr;

	/** Played on each trigger pull while jammed (dry click). Falls back to JamSound. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability|Sound")
	TObjectPtr<USoundBase> JammedClickSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability|Sound")
	TObjectPtr<USoundBase> BrokenSound = nullptr;

	/** Called before an attack. False = no attack (broken or jammed); wears the weapon when true. */
	UFUNCTION(BlueprintCallable, Category = "Durability")
	bool TryUse();

	/** The checks of TryUse (broken, jammed, jam roll with its sounds) without the wear: call WearFromUse after
	 *  the attack, if it wore the weapon (a melee weapon only wears when it hits). */
	UFUNCTION(BlueprintCallable, Category = "Durability")
	bool TryUseWithoutWear();

	/** Wear of one attack (WearPerAttack). */
	UFUNCTION(BlueprintCallable, Category = "Durability")
	void WearFromUse() { Wear(WearPerAttack); }

	UFUNCTION(BlueprintCallable, Category = "Durability")
	void Wear(float Amount);

	/** Makeshift repair: like Repair, but lowers RepairCeiling by CeilingLossPerPatch first. */
	UFUNCTION(BlueprintCallable, Category = "Durability|Repair")
	void PatchUp(float Amount);

	/** Repair with real parts: as new, ceiling included, jam cleared. */
	UFUNCTION(BlueprintCallable, Category = "Durability|Repair")
	void Overhaul();

	/** False when nothing is left to gain from PatchUp / Repair at the current ceiling. */
	UFUNCTION(BlueprintPure, Category = "Durability|Repair")
	bool CanPatchUp() const;

	/** 1 in good shape, WornDamageShare when about to break, BrokenDamageShare when broken. */
	UFUNCTION(BlueprintPure, Category = "Durability|Damage")
	float GetDamageMultiplier() const;

	/** Restores a saved jam (no sound, no event). */
	void SetJammed(bool bInJammed) { bJammed = bInJammed; }

	/** Player text for a condition: "worn", "damaged"... (Game Texts: Weapon.Condition.*). */
	UFUNCTION(BlueprintPure, Category = "Durability")
	static FText GetConditionText(EWeaponCondition Condition);

	UFUNCTION(BlueprintCallable, Category = "Durability")
	void Repair(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Durability")
	void SetDurability(float NewDurability);

	UFUNCTION(BlueprintPure, Category = "Durability")
	float GetDurabilityPercent() const { return MaxDurability > 0.f ? CurrentDurability / MaxDurability : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Durability")
	bool IsBroken() const { return CurrentDurability <= 0.f; }

	UFUNCTION(BlueprintPure, Category = "Durability")
	EWeaponCondition GetCondition() const;

	UFUNCTION(BlueprintPure, Category = "Durability|Jam")
	bool IsJammed() const { return bJammed; }

	UFUNCTION(BlueprintPure, Category = "Durability|Jam")
	bool IsClearingJam() const { return bClearingJam; }

	/** Starts clearing the jam (JamClearTime). False if not jammed or already clearing. */
	UFUNCTION(BlueprintCallable, Category = "Durability|Jam")
	bool ClearJam();

	/** 1 for a weapon in good shape, up to MaxSpreadMultiplier near breaking. */
	UFUNCTION(BlueprintPure, Category = "Durability|Accuracy")
	float GetSpreadMultiplier() const;

	UPROPERTY(BlueprintAssignable, Category = "Durability")
	FOnWeaponJamCleared OnJamCleared;

	UPROPERTY(BlueprintAssignable, Category = "Durability")
	FOnWeaponDurabilityChanged OnDurabilityChanged;

	UPROPERTY(BlueprintAssignable, Category = "Durability")
	FOnWeaponJammed OnJammed;

	UPROPERTY(BlueprintAssignable, Category = "Durability")
	FOnWeaponBroken OnBroken;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void PlaySoundAtOwner(USoundBase* Sound) const;
	void FinishClearingJam();

	bool bJammed = false;
	bool bClearingJam = false;
	FTimerHandle ClearJamTimer;
};
