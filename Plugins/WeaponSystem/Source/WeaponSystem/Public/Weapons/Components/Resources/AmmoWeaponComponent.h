/*
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Class: "AmmoWeaponComponent" Header
 * Notes: Magazine and reserve ammo, timed reload.
 */

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Weapons/Components/Resources/WeaponResourceComponentBase.h"
#include "AmmoWeaponComponent.generated.h"

class USoundBase;
class UWeaponData;

/**
 * Magazine + spare ammo, with a timed reload.
 *
 * - Consume() takes AmmoPerShot rounds from the magazine (EmptySound when empty, optional auto reload).
 * - Reload() takes ReloadTime seconds (from this component, or the weapon data when ReloadTime < 0),
 *   fires OnReloadStarted / OnReloadFinished, and fills the magazine from the spare ammo.
 * - Spare ammo: if AmmoType is set and the weapon owner (or one of its components) implements
 *   IWeaponAmmoSourceInterface, the rounds are taken from there (the ammo boxes of the inventory);
 *   otherwise from CurrentReserveAmmo. MaxReserveAmmo = -1 means infinite spare ammo.
 */
UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class WEAPONSYSTEM_API UAmmoWeaponComponent : public UWeaponResourceComponentBase
{
	GENERATED_BODY()

public:	
	UAmmoWeaponComponent();

	virtual bool CanConsume() const override;
	virtual bool Consume() override;
	virtual void Reload() override;
	virtual void CancelReload() override;
	virtual float GetResourcePercent() const override;
	virtual bool IsReloading() const override { return bIsReloading; }
	virtual bool CanInterruptReload() const override { return bLoadsOneByOne && CurrentMagazine >= AmmoPerShot; }
	virtual bool CanReload() override;
	virtual FString GetAmmoDisplayText() const override;
	virtual void SetCurrentAmmo(int32 mCurrentAmmo) override;
	virtual int GetCurrentAmmo() const override {return CurrentMagazine;}

	/** Spare rounds: from the ammo source if there is one, else CurrentReserveAmmo. -1 = infinite. */
	UFUNCTION(BlueprintPure, Category = "Ammo|Reserve")
	int32 GetReserveAmmo() const;

	/** Adds spare rounds to the weapon's own reserve (picked up ammo when there is no ammo source). */
	UFUNCTION(BlueprintCallable, Category = "Ammo|Reserve")
	void AddReserveAmmo(int32 Amount);

	/** Sets everything from the weapon data (weapons built without a Blueprint). MagazineScale, ReloadScale:
	 *  the weapon's quirks. */
	void ConfigureFromData(const UWeaponData& Data, float MagazineScale = 1.f, float ReloadScale = 1.f);

	/** Restores a saved weapon: rounds in the magazine and in its own reserve (negative = keep). */
	void RestoreRounds(int32 Magazine, int32 Reserve);

	/** Empties the magazine and returns the rounds taken out (strip a weapon, sort ammo). */
	UFUNCTION(BlueprintCallable, Category = "Ammo|Magazine")
	int32 Unload();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo|Magazine")
	int32 MaxMagazineSize = 30;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo|Magazine")
	int32 CurrentMagazine = 30;

	/** -1 = infinite spare ammo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo|Reserve")
	int32 MaxReserveAmmo = 120;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo|Reserve")
	int32 CurrentReserveAmmo = 120;

	/** Kind of round (Ammo.Pistol, Ammo.Shells...). When set, spare ammo comes from the owner's ammo
	 *  source (IWeaponAmmoSourceInterface) if it has one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo|Reserve")
	FGameplayTag AmmoType;

	/** Seconds a reload takes. < 0 = use the weapon data's Reload Time. 0 = instant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo|Reload")
	float ReloadTime = -1.f;

	/** Loads one round per ReloadTime until full; CancelReload (firing does it) keeps what is loaded. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo|Reload")
	bool bLoadsOneByOne = false;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	bool bIsReloading = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo")
	bool bAutoReload = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo")
	USoundBase* EmptySound;

	UPROPERTY(EditAnywhere, Category = "Ammo|SFX")
	USoundBase* ReloadSound;

	void CompleteReload();

	UPROPERTY(EditAnywhere, Category = "Ammo|Consume")
	int32 AmmoPerShot = 1;

private:
	float GetEffectiveReloadTime() const;
	UObject* FindAmmoSource() const;
	void Broadcast();

	FTimerHandle ReloadTimerHandle;
};
