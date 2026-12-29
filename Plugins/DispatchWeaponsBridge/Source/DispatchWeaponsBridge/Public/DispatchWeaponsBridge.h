#pragma once

#include "CoreMinimal.h"
#include "Dispatch/Core/DispatchCrewTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DispatchWeaponsBridge.generated.h"

class AWeaponBase;
class UDispatchSubsystem;
class UItemDefinition;
class UWeaponsManagerComponent;
struct FWeaponState;

/**
 * Keeps the wear of weapons that pass between the player and the control room armory, whoever moves them
 * (the armory rack, a terminal, a Blueprint): a weapon item taken from the armory arrives in the player's
 * hands in the condition it had there, empty; one put in from a bag goes in as a found weapon, not as new.
 * Nothing to place.
 */
UCLASS()
class DISPATCHWEAPONSBRIDGE_API UDispatchWeaponsBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void HandleStockpileChanged();

	bool ResolveItemState(const UItemDefinition* Item, FWeaponState& OutState);
	static float GetDepositCondition(const UItemDefinition* Item);

	/** A weapon that has just left the armory. */
	struct FTakenWeapon
	{
		TSoftObjectPtr<UObject> Item;
		float Condition01 = 1.f;
		uint64 Frame = 0;
	};

	UPROPERTY(Transient)
	TObjectPtr<UDispatchSubsystem> Dispatch = nullptr;

	/** Armory as it was at the last change: tells which line went down. */
	UPROPERTY(Transient)
	TArray<FDispatchStockpileItem> Known;

	TArray<FTakenWeapon> JustTaken;
};

/** Hands <-> armory, for Blueprints and the armory rack. */
UCLASS()
class DISPATCHWEAPONSBRIDGE_API UDispatchWeaponsLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** True if the crew can use this weapon: it came from an item with a Dispatch Gear fragment, and is not broken. */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Weapons")
	static bool CanStoreWeapon(const AWeaponBase* Weapon);

	/**
	 * Puts a carried weapon in the armory with its wear. Its rounds go back to its holder's bags, else to the
	 * stores. A weapon in the armory loses its quirk and its past repairs: the crew takes it as it is.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Weapons")
	static bool StoreWeapon(UWeaponsManagerComponent* Holder, AWeaponBase* Weapon);

	/** Index in the armory of the weapon in the best condition the player can carry, or -1. */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Weapons", meta = (WorldContext = "WorldContextObject"))
	static int32 FindBestWeapon(const UObject* WorldContextObject);

	/** Takes a weapon of the armory (index in GetStockpileItems) in hand, with its wear, empty. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Weapons")
	static bool TakeWeapon(UWeaponsManagerComponent* Holder, int32 StockpileIndex);
};
