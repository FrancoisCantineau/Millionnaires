#pragma once

#include "CoreMinimal.h"
#include "Dispatch/Agents/DispatchGearDefinition.h"
#include "Dispatch/Core/DispatchServices.h"
#include "ItemFragment.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DispatchInventoryBridge.generated.h"

class UInventoryComponent;
class UItemDefinition;

/**
 * Item fragment: what this item is worth to a crew member sent out (a shotgun: +3 combat,
 * combat power 0.5, wears 10% per fight). Add it to a weapon or tool item asset; the item can
 * then be equipped in the Dispatch. DisplayName empty = the item's own name.
 */
UCLASS(meta = (DisplayName = "Dispatch Gear"))
class DISPATCHINVENTORYBRIDGE_API UDispatchGearFragment : public UItemFragment
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch")
	FDispatchGearStats Stats;
};

/**
 * Item fragment: depositing this item at the control room adds UnitsPerItem of Resource to the
 * Dispatch stores (a ration pack = 1 Resource.Food.Preserved). The FPS run feeds the crew.
 */
UCLASS(meta = (DisplayName = "Dispatch Supply"))
class DISPATCHINVENTORYBRIDGE_API UDispatchSupplyFragment : public UItemFragment
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch", meta = (Categories = "Resource"))
	FGameplayTag Resource;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch", meta = (ClampMin = "0.0"))
	float UnitsPerItem = 1.f;
};

/** Reads gear stats from inventory items (Dispatch Gear fragment), then from Dispatch gear assets.
 *  Also moves things between the player's inventories and the control room. */
UCLASS()
class DISPATCHINVENTORYBRIDGE_API UDispatchInventoryLoadoutService : public UDispatchLoadoutService
{
	GENERATED_BODY()

public:
	virtual bool GetGearStats_Implementation(const TSoftObjectPtr<UObject>& Item, FDispatchGearStats& OutStats) override;
	virtual bool SupportsPlayerItems_Implementation() override { return true; }
	virtual void GetPlayerItems_Implementation(AActor* Player, TArray<FDispatchHaulEntry>& OutItems) override;
	virtual bool DepositPlayerItem_Implementation(AActor* Player, const TSoftObjectPtr<UObject>& Item, FDispatchHaulEntry& OutDeposited) override;
	virtual bool CanPlayerCarry_Implementation(const TSoftObjectPtr<UObject>& Item) override;
	virtual bool GivePlayerItem_Implementation(AActor* Player, int32 StockpileIndex) override;
};

/** Installs the inventory loadout service in the Dispatch. Nothing to place. */
UCLASS()
class DISPATCHINVENTORYBRIDGE_API UDispatchInventoryBridgeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UDispatchInventoryLoadoutService> Service;
};

/** Control room armory and stores, for Blueprints (a locker, a supply hatch, a terminal). */
UCLASS()
class DISPATCHINVENTORYBRIDGE_API UDispatchInventoryLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Moves up to Count items of a slot into the Dispatch: supplies become stores (Dispatch Supply
	 * fragment), gear goes to the armory (Dispatch Gear fragment), anything else to the armory too
	 * when bAcceptAnyItem. Returns how many items left the inventory.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Inventory", meta = (WorldContext = "WorldContextObject"))
	static int32 DepositSlotToDispatch(const UObject* WorldContextObject, UInventoryComponent* Inventory, int32 SlotIndex, int32 Count = 1, bool bAcceptAnyItem = false);

	/** Deposits every supply item (Dispatch Supply fragment) of the inventory. Returns units added to the stores. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Inventory", meta = (WorldContext = "WorldContextObject"))
	static float DepositAllSupplies(const UObject* WorldContextObject, UInventoryComponent* Inventory);

	/** Takes up to Count items from the Dispatch armory line StockpileIndex into the inventory. Returns how many moved. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Inventory", meta = (WorldContext = "WorldContextObject"))
	static int32 WithdrawFromDispatch(const UObject* WorldContextObject, UInventoryComponent* Inventory, int32 StockpileIndex, int32 Count = 1);

	/** Takes up to Count of a supply item (Dispatch Supply fragment) out of the stores, into the inventories of
	 *  Player: rounds the crew brought back, rations. Returns how many. */
	UFUNCTION(BlueprintCallable, Category = "Dispatch|Inventory")
	static int32 TakeSupplies(AActor* Player, UItemDefinition* Item, int32 Count = 1);

	/** How many of a supply item the stores can still give. */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Inventory", meta = (WorldContext = "WorldContextObject"))
	static int32 CountSuppliesLeft(const UObject* WorldContextObject, const UItemDefinition* Item);

	UFUNCTION(BlueprintPure, Category = "Dispatch|Inventory")
	static bool IsDispatchGear(const UItemDefinition* Item);

	UFUNCTION(BlueprintPure, Category = "Dispatch|Inventory")
	static bool IsDispatchSupply(const UItemDefinition* Item);
};
