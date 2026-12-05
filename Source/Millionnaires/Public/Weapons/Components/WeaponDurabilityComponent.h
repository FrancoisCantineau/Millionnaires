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

/**
 * Durability of a weapon. Add it to a weapon Blueprint to opt in; weapons without it work as before.
 * AWeaponBase::PerformAttack asks TryUse() before each attack:
 * - broken weapon: the attack does not happen (BrokenSound),
 * - worn weapon: it can jam (the attack does not happen, OnJammed: play a clear-the-jam animation),
 * - otherwise the attack happens and the weapon wears by WearPerAttack.
 * Repair() at the control room workbench, with spare parts, etc.
 */
UCLASS(ClassGroup = (Weapon), meta = (BlueprintSpawnableComponent))
class MILLIONNAIRES_API UWeaponDurabilityComponent : public UActorComponent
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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability|Sound")
	TObjectPtr<USoundBase> JamSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability|Sound")
	TObjectPtr<USoundBase> BrokenSound = nullptr;

	/** Called before an attack. False = no attack (broken or jammed); wears the weapon when true. */
	UFUNCTION(BlueprintCallable, Category = "Durability")
	bool TryUse();

	UFUNCTION(BlueprintCallable, Category = "Durability")
	void Wear(float Amount);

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

	UPROPERTY(BlueprintAssignable, Category = "Durability")
	FOnWeaponDurabilityChanged OnDurabilityChanged;

	UPROPERTY(BlueprintAssignable, Category = "Durability")
	FOnWeaponJammed OnJammed;

	UPROPERTY(BlueprintAssignable, Category = "Durability")
	FOnWeaponBroken OnBroken;

protected:
	virtual void BeginPlay() override;

private:
	void PlaySoundAtOwner(USoundBase* Sound) const;
};
