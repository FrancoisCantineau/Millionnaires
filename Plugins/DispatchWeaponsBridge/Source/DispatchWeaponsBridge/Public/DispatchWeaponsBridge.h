#pragma once

#include "CoreMinimal.h"
#include "Dispatch/Core/DispatchCrewTypes.h"
#include "Dispatch/Core/DispatchServices.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DispatchWeaponsBridge.generated.h"

class AWeaponBase;
class UDispatchSubsystem;
class UItemDefinition;
class UWeaponsManagerComponent;
struct FWeaponState;

/**
 * Put in front of the Dispatch's loadout service: the weapons the player holds are part of what they can hand
 * to the crew, with what is in their bags. Everything else goes to the service that was there (Inner).
 */
UCLASS()
class DISPATCHWEAPONSBRIDGE_API UDispatchWeaponsLoadoutService : public UDispatchLoadoutService
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient)
	TObjectPtr<UDispatchLoadoutService> Inner = nullptr;

	virtual bool GetGearStats_Implementation(const TSoftObjectPtr<UObject>& Item, FDispatchGearStats& OutStats) override;
	virtual void OnGearBroken_Implementation(FName AgentId, const FDispatchLoadoutEntry& Entry) override;
	virtual float GetDepositCondition_Implementation(const TSoftObjectPtr<UObject>& Item) override;
	virtual bool SupportsPlayerItems_Implementation() override;
	virtual void GetPlayerItems_Implementation(AActor* Player, TArray<FDispatchHaulEntry>& OutItems) override;
	virtual bool DepositPlayerItem_Implementation(AActor* Player, const TSoftObjectPtr<UObject>& Item, FDispatchHaulEntry& OutDeposited) override;
	virtual bool CanPlayerCarry_Implementation(const TSoftObjectPtr<UObject>& Item) override;
	virtual bool GivePlayerItem_Implementation(AActor* Player, int32 StockpileIndex) override;
};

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
	void InstallService();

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

	UPROPERTY(Transient)
	TObjectPtr<UDispatchWeaponsLoadoutService> Service = nullptr;

	FDelegateHandle WorldHandle;
};

/** Hands <-> armory, for Blueprints and the armory rack. */
UCLASS()
class DISPATCHWEAPONSBRIDGE_API UDispatchWeaponsLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** True if the crew can use this weapon: it came from an item with a Dispatch Gear fragment,
	 *  and is not broken. */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Weapons")
	static bool CanStoreWeapon(const AWeaponBase* Weapon);

	/**
	 * Puts a carried weapon in the armory with its wear. Its rounds go back to its holder's bags; those without
	 * room stay in it, for the crew. A weapon in the armory loses its quirk and the trace of its past repairs.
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
