#pragma once

#include "CoreMinimal.h"
#include "ItemFragment.h"
#include "ConsumableItemFragment.generated.h"

class UConsumableConfig;

/**
 * Add this fragment to a UItemDefinition to make the item usable: using it applies the effects
 * of Config (heal, feed, recharge a battery...) to the user.
 */
UCLASS(meta = (DisplayName = "Consumable"))
class INVENTORYCONSUMABLES_API UConsumableItemFragment : public UItemFragment
{
	GENERATED_BODY()

public:
	/** Effects applied on use, and whether the item is used up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Consumable")
	TObjectPtr<UConsumableConfig> Config;
};
