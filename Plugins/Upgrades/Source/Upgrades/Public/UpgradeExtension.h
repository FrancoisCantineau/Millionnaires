#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Object.h"
#include "UObject/ObjectKey.h"
#include "UpgradeExtension.generated.h"

class AActor;
class UItemDefinition;
class UUpgradeSubsystem;

/**
 * How the upgrade system reaches the rest of the game without knowing it. Bridges subclass this in
 * C++; every non-abstract subclass that is loaded is created once by UUpgradeSubsystem (disable the
 * bridge plugin and its extension is simply gone). Blueprint or extra classes can be listed in
 * Project Settings > Game > Upgrades > Extra Extensions.
 *
 * Override only what the extension is about:
 * - ApplyUpgrades: write the upgraded stats on the gear of an actor carrying a UUpgradeReceiverComponent
 *   (use GetStat and GetBaseline so applying twice gives the same result),
 * - money: GetCurrencyBalance / SpendCurrency,
 * - shared stocks a workbench can draw materials from: CountStockMaterial / TakeStockMaterial,
 * - recipe actions (repair the weapon in hand...): HandlesAction / CanPerformAction / PerformAction.
 */
UCLASS(Abstract)
class UPGRADES_API UUpgradeExtension : public UObject
{
	GENERATED_BODY()

public:
	/** Called once the subsystem is ready. */
	virtual void InitializeExtension(UUpgradeSubsystem* InSubsystem);
	virtual void DeinitializeExtension();

	/** Writes the current upgrades on Actor's gear. Called when the actor registers and after every change. */
	virtual void ApplyUpgrades(AActor* Actor) {}

	/** Actor no longer receives upgrades (destroyed, level change): unbind what was bound on it. */
	virtual void ForgetActor(AActor* Actor) {}

	/** True and OutBalance set if this extension knows Payer's money in Currency. */
	virtual bool GetCurrencyBalance(const AActor* Payer, FGameplayTag Currency, int32& OutBalance) const { return false; }

	/** True if Amount was paid. Only called after GetCurrencyBalance said it is enough. */
	virtual bool SpendCurrency(AActor* Payer, FGameplayTag Currency, int32 Amount) { return false; }

	/** Units of Item this extension can provide on top of the inventories (a shared stock). */
	virtual int32 CountStockMaterial(const UItemDefinition* Item, const AActor* User, const AActor* Station) const { return 0; }

	/** Takes up to Count units of Item from that stock. Returns how many were taken. */
	virtual int32 TakeStockMaterial(const UItemDefinition* Item, int32 Count, AActor* User, AActor* Station) { return 0; }

	virtual bool HandlesAction(FGameplayTag Action) const { return false; }

	/** False (and a reason for the screen) if the action cannot be done now (no weapon in hand...). */
	virtual bool CanPerformAction(FGameplayTag Action, const AActor* User, FText& OutReason) const { return true; }

	virtual void PerformAction(FGameplayTag Action, float Magnitude, AActor* User, AActor* Station) {}

	UUpgradeSubsystem* GetSubsystem() const;

protected:
	/** (Base + adds) * multipliers of every installed rank that changes Stat for Subject. Base if no subsystem. */
	float GetStat(FGameplayTag Stat, float Base, const UObject* Subject = nullptr) const;

	/**
	 * The value Target had before any upgrade, remembered the first time it is asked for Key.
	 * Write GetStat(Stat, GetBaseline(Target, Key, Current)) back on Target: idempotent.
	 */
	float GetBaseline(const UObject* Target, FName Key, float CurrentValue);

	/** Forgets the baselines of destroyed objects. */
	void PruneBaselines();

private:
	TWeakObjectPtr<UUpgradeSubsystem> Subsystem;

	TMap<FObjectKey, TMap<FName, float>> Baselines;
};
