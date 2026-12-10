#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "ShopSubsystem.generated.h"

/** Saved state of one kiosk. */
USTRUCT(BlueprintType)
struct SHOPSYSTEM_API FShopKioskState
{
	GENERATED_BODY()

	/** Purchases left per offer (-1 = unlimited). */
	UPROPERTY(BlueprintReadWrite, Category = "Shop")
	TArray<int32> StockLeft;

	/** Item waiting in the delivery hatch (paid, not taken). */
	UPROPERTY(BlueprintReadWrite, Category = "Shop")
	FSoftObjectPath HatchItem;

	UPROPERTY(BlueprintReadWrite, Category = "Shop")
	int32 HatchQuantity = 0;
};

USTRUCT()
struct SHOPSYSTEM_API FShopSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FName, FShopKioskState> Kiosks;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShopsRestored);

/** Remembers every kiosk's stock and hatch. Saved (global record "Shops"). */
UCLASS()
class SHOPSYSTEM_API UShopSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	bool FindKiosk(FName KioskId, FShopKioskState& OutState) const;
	void StoreKiosk(FName KioskId, const FShopKioskState& State);

	UFUNCTION(BlueprintCallable, Category = "Shop")
	void ResetAllKiosks();

	UPROPERTY(BlueprintAssignable, Category = "Shop")
	FOnShopsRestored OnShopsRestored;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	TMap<FName, FShopKioskState> Kiosks;
};
