#include "CrewRescueTypes.h"

#include "GameFramework/Actor.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "LockableInterface.h"
#include "RecruitableCrewComponent.h"

UItemDefinition* UCrewRequirement_GiveItem::FindMatchingItem(const AActor* Recruiter) const
{
	if (!Recruiter)
	{
		return nullptr;
	}
	for (const UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Recruiter))
	{
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			if (Slot.IsEmpty())
			{
				continue;
			}
			const bool bMatches = (Item && Slot.ItemDef == Item) || (!Item && ItemCategory.IsValid() && Slot.ItemDef->Categories.HasTag(ItemCategory));
			if (bMatches && UInventoryFunctionLibrary::GetActorItemCount(Recruiter, Slot.ItemDef) >= Quantity)
			{
				return Slot.ItemDef;
			}
		}
	}
	return nullptr;
}

bool UCrewRequirement_GiveItem::IsMet_Implementation(AActor* Crewmate, AActor* Recruiter) const
{
	return FindMatchingItem(Recruiter) != nullptr;
}

void UCrewRequirement_GiveItem::Fulfil_Implementation(AActor* Crewmate, AActor* Recruiter)
{
	if (!bConsume)
	{
		return;
	}
	UItemDefinition* Given = FindMatchingItem(Recruiter);
	int32 Left = Quantity;
	for (UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Recruiter))
	{
		if (Left <= 0 || !Given)
		{
			break;
		}
		Left -= Inventory->RemoveItem(Given, Left);
	}
}

bool UCrewRequirement_RoomUnlocked::IsMet_Implementation(AActor* Crewmate, AActor* Recruiter) const
{
	AActor* RoomActor = Room.Get();
	if (!RoomActor && Crewmate)
	{
		if (const URecruitableCrewComponent* Crew = Crewmate->FindComponentByClass<URecruitableCrewComponent>())
		{
			RoomActor = Crew->RoomDoor.Get();
		}
	}
	return !RoomActor || !ILockableInterface::IsObjectLocked(RoomActor);
}
