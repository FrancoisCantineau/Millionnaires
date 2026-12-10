#include "SurvivorTypes.h"

#include "Event/GameplayEventBus.h"
#include "GameFramework/Actor.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "SurvivorComponent.h"
#include "SurvivorsLog.h"

// ---------------------------------------------------------------------------------------------
// Conditions
// ---------------------------------------------------------------------------------------------

UItemDefinition* USurvivorCondition_GiveItem::FindMatchingItem(const AActor* Player) const
{
	if (!Player)
	{
		return nullptr;
	}
	if (Item)
	{
		return UInventoryFunctionLibrary::GetActorItemCount(Player, Item) >= Quantity ? Item.Get() : nullptr;
	}
	if (!ItemCategory.IsValid())
	{
		return nullptr;
	}
	for (const UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Player))
	{
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			if (!Slot.IsEmpty() && Slot.ItemDef->Categories.HasTag(ItemCategory)
				&& UInventoryFunctionLibrary::GetActorItemCount(Player, Slot.ItemDef) >= Quantity)
			{
				return Slot.ItemDef;
			}
		}
	}
	return nullptr;
}

bool USurvivorCondition_GiveItem::IsMet_Implementation(USurvivorComponent* Survivor, AActor* Player) const
{
	return FindMatchingItem(Player) != nullptr;
}

void USurvivorCondition_GiveItem::Fulfil_Implementation(USurvivorComponent* Survivor, AActor* Player)
{
	UItemDefinition* Given = FindMatchingItem(Player);
	int32 Left = Quantity;
	for (UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Player))
	{
		if (Left <= 0 || !Given)
		{
			break;
		}
		Left -= Inventory->RemoveItem(Given, Left);
	}
}

bool USurvivorCondition_Event::IsMet_Implementation(USurvivorComponent* Survivor, AActor* Player) const
{
	return Survivor && Survivor->HasSeenEventFor(this);
}

bool USurvivorCondition_Event::MatchesEvent(const FEventContext& Context) const
{
	if (!RequiredName.IsNone() && Context.Name != RequiredName)
	{
		return false;
	}
	return RequiredTags.IsEmpty() || Context.AdditionalTags.HasAll(RequiredTags);
}

bool USurvivorCondition_Trust::IsMet_Implementation(USurvivorComponent* Survivor, AActor* Player) const
{
	return Survivor && Survivor->GetTrust() >= MinTrust;
}

// ---------------------------------------------------------------------------------------------
// Rewards
// ---------------------------------------------------------------------------------------------

void USurvivorReward_GiveItem::Grant_Implementation(USurvivorComponent* Survivor, AActor* Player)
{
	if (!Item || !Player)
	{
		return;
	}
	const int32 Added = UInventoryFunctionLibrary::AddItemToActor(Player, Item, Quantity);
	if (Added < Quantity)
	{
		UE_LOG(LogSurvivors, Warning, TEXT("%s: only %d of %d %s fit in the player's inventories."),
			Survivor ? *Survivor->SurvivorId.ToString() : TEXT("?"), Added, Quantity, *Item->GetName());
	}
}

void USurvivorReward_Teach::Grant_Implementation(USurvivorComponent* Survivor, AActor* Player)
{
	const FGameplayTag EventTag = FGameplayTag::RequestGameplayTag(KnowledgeEventTag, /*ErrorIfNotFound*/ false);
	UGameplayEventBus* Bus = UGameplayEventBus::Get(Survivor);
	if (!EventTag.IsValid() || !Bus || Knowledge.IsEmpty())
	{
		return;
	}
	FEventContext Context = FEventContext::Make(EventTag, Survivor ? Survivor->GetOwner() : nullptr, Player);
	Context.AdditionalTags = Knowledge;
	Bus->Broadcast(EventTag, Context);
}

void USurvivorReward_Trust::Grant_Implementation(USurvivorComponent* Survivor, AActor* Player)
{
	if (Survivor)
	{
		Survivor->AddTrust(Delta);
	}
}

void USurvivorReward_OpenHideout::Grant_Implementation(USurvivorComponent* Survivor, AActor* Player)
{
	if (Survivor)
	{
		Survivor->OpenHideout(Player);
	}
}

void USurvivorReward_Leave::Grant_Implementation(USurvivorComponent* Survivor, AActor* Player)
{
	if (Survivor)
	{
		Survivor->Leave();
	}
}

void USurvivorReward_PublishEvent::Grant_Implementation(USurvivorComponent* Survivor, AActor* Player)
{
	UGameplayEventBus* Bus = UGameplayEventBus::Get(Survivor);
	if (!EventTag.IsValid() || !Bus || !Survivor)
	{
		return;
	}
	FEventContext Context = FEventContext::Make(EventTag, Survivor->GetOwner(), Player);
	Context.AdditionalTags = AdditionalTags;
	Context.Name = Name.IsNone() ? Survivor->SurvivorId : Name;
	Context.Payload = Payload ? Payload.Get() : Survivor->Profile.Get();
	Bus->Broadcast(EventTag, Context);
}
