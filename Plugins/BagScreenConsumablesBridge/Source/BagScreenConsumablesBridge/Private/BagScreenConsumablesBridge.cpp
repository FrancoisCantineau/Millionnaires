#include "BagScreenConsumablesBridge.h"

#include "BagScreenSubsystem.h"
#include "Consumable/ConsumableConfig.h"
#include "ConsumableItemFragment.h"
#include "ConsumableItemLibrary.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "InventoryComponent.h"
#include "ItemDefinition.h"
#include "NativeGameplayTags.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "BagScreenConsumablesBridge"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_BagConsumables_Used, "Event.Consumable.Used");

namespace BagScreenConsumablesPrivate
{
	static FText GetLabel(const FGameplayTagContainer& Effects)
	{
		// By name: the effects belong to other plugins.
		for (const FGameplayTag& Effect : Effects)
		{
			const FString Name = Effect.ToString();
			if (Name == TEXT("Consumable.Health"))
			{
				return GameText::Get(TEXT("Bag.Use.Health"), LOCTEXT("UseHealth", "Treat a wound"));
			}
			if (Name == TEXT("Consumable.Food"))
			{
				return GameText::Get(TEXT("Bag.Use.Food"), LOCTEXT("UseFood", "Eat"));
			}
			if (Name == TEXT("Consumable.Battery"))
			{
				return GameText::Get(TEXT("Bag.Use.Battery"), LOCTEXT("UseBattery", "Change the battery"));
			}
		}
		return GameText::Get(TEXT("Bag.Use"), LOCTEXT("Use", "Use"));
	}
}

bool UBagScreenConsumablesBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UBagScreenConsumablesBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UBagScreenSubsystem* Bag = UBagScreenSubsystem::Get(&InWorld))
	{
		Bag->OnDescribe.AddUObject(this, &UBagScreenConsumablesBridge::Describe);
	}
}

void UBagScreenConsumablesBridge::Describe(AActor& User, FBagEntry& Entry)
{
	const UItemDefinition* Item = Entry.Item.Get();
	const UConsumableItemFragment* Fragment = Item ? Item->FindFragment<UConsumableItemFragment>() : nullptr;
	if (!Entry.Inventory.IsValid() || !Fragment || !UConsumableItemLibrary::IsConsumable(Item))
	{
		return;
	}
	const FGameplayTagContainer Effects = Fragment->Config->GetEffectTags();
	FBagAction& Use = Entry.Actions.AddDefaulted_GetRef();
	Use.Id = TEXT("Use");
	Use.Label = BagScreenConsumablesPrivate::GetLabel(Effects);
	Use.bEnabled = UConsumableItemLibrary::CanUseItem(Item, &User);
	Use.Help = GameText::Get(TEXT("Bag.Use.NotNeeded"), LOCTEXT("NotNeeded", "No need for that now."));
	Use.Run = [WeakUser = TWeakObjectPtr<AActor>(&User), Inventory = Entry.Inventory, Slot = Entry.SlotIndex, Effects, Help = Use.Help]()
	{
		AActor* Eater = WeakUser.Get();
		if (UConsumableItemLibrary::UseItemInSlot(Inventory.Get(), Slot, Eater) != EConsumableResult::Success)
		{
			return Help;
		}
		// As the quick use keys do.
		if (UGameplayEventBus* Bus = UGameplayEventBus::Get(Eater))
		{
			Bus->PublishEventWithDetails(TAG_BagConsumables_Used, Eater, Effects, 0.f, NAME_None, Eater);
		}
		return FText::GetEmpty();
	};
}

#undef LOCTEXT_NAMESPACE
