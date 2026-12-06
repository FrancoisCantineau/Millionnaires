#include "InventoryFunctionLibrary.h"

#include "GameFramework/Actor.h"
#include "InventoryComponent.h"
#include "RestrictedInventoryComponent.h"

int32 UInventoryFunctionLibrary::TransferItem(UInventoryComponent* Source, UInventoryComponent* Destination, UItemDefinition* Item, int32 Quantity)
{
	if (!Source || !Destination || Source == Destination || !Item || Quantity <= 0)
	{
		return 0;
	}

	const int32 ToMove = FMath::Min3(Quantity, Source->GetItemCount(Item), Destination->GetRoomFor(Item));
	if (ToMove <= 0)
	{
		return 0;
	}

	const int32 Removed = Source->RemoveItem(Item, ToMove);
	const int32 Added = Destination->AddItem(Item, Removed);
	if (Added < Removed)
	{
		// Should not happen (room was checked), but never lose items.
		Source->AddItem(Item, Removed - Added);
	}
	return Added;
}

TArray<UInventoryComponent*> UInventoryFunctionLibrary::GetActorInventories(const AActor* Actor)
{
	TArray<UInventoryComponent*> Result;
	if (!Actor)
	{
		return Result;
	}

	TInlineComponentArray<UInventoryComponent*> All(Actor);
	TArray<UInventoryComponent*> General;
	for (UInventoryComponent* Inventory : All)
	{
		const URestrictedInventoryComponent* Restricted = Cast<URestrictedInventoryComponent>(Inventory);
		if (Restricted && Restricted->IsSpecialized())
		{
			Result.Add(Inventory);
		}
		else
		{
			General.Add(Inventory);
		}
	}
	Result.Append(General);
	return Result;
}

int32 UInventoryFunctionLibrary::AddItemToActor(AActor* Actor, UItemDefinition* Item, int32 Quantity)
{
	if (!Actor || !Item || Quantity <= 0)
	{
		return 0;
	}

	int32 Added = 0;
	for (UInventoryComponent* Inventory : GetActorInventories(Actor))
	{
		if (Added >= Quantity)
		{
			break;
		}
		Added += Inventory->AddItem(Item, Quantity - Added);
	}
	return Added;
}

int32 UInventoryFunctionLibrary::GetActorRoomForItem(const AActor* Actor, const UItemDefinition* Item)
{
	int64 Room = 0;
	for (const UInventoryComponent* Inventory : GetActorInventories(Actor))
	{
		Room += Inventory->GetRoomFor(Item);
	}
	return static_cast<int32>(FMath::Min<int64>(Room, MAX_int32));
}

int32 UInventoryFunctionLibrary::GetActorItemCount(const AActor* Actor, const UItemDefinition* Item)
{
	int32 Count = 0;
	for (const UInventoryComponent* Inventory : GetActorInventories(Actor))
	{
		Count += Inventory->GetItemCount(Item);
	}
	return Count;
}
