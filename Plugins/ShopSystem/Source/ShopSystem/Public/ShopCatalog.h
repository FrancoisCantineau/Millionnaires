#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "ShopCatalog.generated.h"

class UItemDefinition;

/** One item on display. */
USTRUCT(BlueprintType)
struct SHOPSYSTEM_API FShopOffer
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	TObjectPtr<UItemDefinition> Item = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (ClampMin = "0"))
	int32 Price = 10;

	/** Units delivered per purchase. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (ClampMin = "1"))
	int32 Quantity = 1;

	/** Purchases available. -1 = unlimited. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (ClampMin = "-1"))
	int32 Stock = 3;
};

/**
 * What a kiosk sells, at which price. Share one catalog between kiosks of the same kind
 * (a pharmacy dispenser, a deck-shop, a security armory that only opens with power).
 * Prices give the economy its shape: food cheap but limited, ammunition dear, a weapon a goal.
 */
UCLASS(BlueprintType)
class SHOPSYSTEM_API UShopCatalog : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Laid out in the display case from top-left, row by row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	TArray<FShopOffer> Offers;

	/** Empty = Currency.Credits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FGameplayTag CurrencyTag;

	/** Money item given as change and as payment for sold valuables. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	TObjectPtr<UItemDefinition> CurrencyItem = nullptr;

	/** The kiosk buys items of SellCategories at SellPrice x SellMultiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Selling")
	bool bBuysItems = false;

	/** Empty = Item.Valuable. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Selling")
	FGameplayTagContainer SellCategories;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Selling", meta = (ClampMin = "0.0"))
	float SellMultiplier = 1.f;
};
