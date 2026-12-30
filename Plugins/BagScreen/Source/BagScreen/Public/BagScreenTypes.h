#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "UObject/WeakObjectPtr.h"

class UInventoryComponent;
class UItemDefinition;

/** One thing that can be done with what is selected. Brought by a bridge (UBagScreenSubsystem::OnDescribeEntry). */
struct BAGSCREEN_API FBagAction
{
	/** "Use", "Equip", "Drop"... */
	FName Id;
	FText Label;
	/** Shown under the actions when this one is selected: why it cannot be done now. */
	FText Help;
	bool bEnabled = true;
	/** The smallest is first. */
	int32 Order = 0;
	/** Does it. What it returns is shown at the bottom of the screen (may be empty). */
	TFunction<FText()> Run;
};

/** One line of the bag: a slot of an inventory, or something a bridge adds (a weapon in hand). */
struct BAGSCREEN_API FBagEntry
{
	FText Name;
	/** Short, at the right of the name: "x3", "worn, 4 rounds". */
	FText Note;
	FText Description;

	/** A slot of an inventory. */
	TWeakObjectPtr<UInventoryComponent> Inventory;
	int32 SlotIndex = INDEX_NONE;
	TWeakObjectPtr<UItemDefinition> Item;
	int32 Quantity = 0;

	/** Anything else carried: what the bridge that added it needs to find it again. */
	TWeakObjectPtr<UObject> Thing;

	TArray<FBagAction> Actions;

	bool IsSameAs(const FBagEntry& Other) const;
	/** The slot still holds this item, the thing still exists. */
	bool IsStillThere() const;
	const FBagAction* FindAction(FName Id) const;
};
