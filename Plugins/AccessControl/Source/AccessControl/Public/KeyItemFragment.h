#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ItemFragment.h"
#include "KeyItemFragment.generated.h"

/**
 * Makes an item a key, badge or keycard. Add it to the item's Fragments.
 * Key ids are hierarchical: a lock asking for Key.Quarters.Cabin12 opens with a key whose id is
 * Key.Quarters.Cabin12 OR Key.Quarters (the quarters master key) OR Key (the captain's pass).
 */
UCLASS(meta = (DisplayName = "Key"))
class ACCESSCONTROL_API UKeyItemFragment : public UItemFragment
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Key")
	FGameplayTagContainer OpensKeyIds;

	/** True if this key opens a lock asking for RequiredKey. */
	bool Opens(const FGameplayTag& RequiredKey) const;
};
