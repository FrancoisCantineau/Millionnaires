#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ItemFragment.generated.h"

/**
 * A piece of behaviour or data attached to a UItemDefinition (Fragments array), edited inline in
 * the item asset. The inventory itself never looks at fragments: other plugins define their own
 * fragment classes (consumable effects, weapon to equip, key id, ...) and read them with
 * UItemDefinition::FindFragmentByClass. This keeps UItemDefinition free of any game-specific field.
 */
UCLASS(Abstract, Blueprintable, BlueprintType, EditInlineNew, DefaultToInstanced, CollapseCategories)
class INVENTORYSYSTEM_API UItemFragment : public UObject
{
	GENERATED_BODY()
};
