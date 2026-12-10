#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ItemFragment.h"
#include "CurrencyItemFragment.generated.h"

/**
 * Makes an item money: a credit chip worth 1, a bundle worth 50... Add it to the item's
 * Fragments, make the item Stackable. Money is then looted, stored and saved like any item.
 * A restricted pocket (URestrictedInventoryComponent) accepting Item.Currency keeps it apart.
 */
UCLASS(meta = (DisplayName = "Currency"))
class SHOPSYSTEM_API UCurrencyItemFragment : public UItemFragment
{
	GENERATED_BODY()

public:
	UCurrencyItemFragment();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Currency")
	FGameplayTag CurrencyTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Currency", meta = (ClampMin = "1"))
	int32 ValuePerUnit = 1;
};
