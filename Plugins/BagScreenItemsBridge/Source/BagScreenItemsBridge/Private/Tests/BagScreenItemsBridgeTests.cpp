#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BagScreenSubsystem.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "InteractionInterface.h"
#include "InventoryComponent.h"
#include "ItemActor.h"
#include "ItemDefinition.h"
#include "Testing/GameTestWorld.h"

/** Nothing is lost between the bag and the floor. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckBagDrop, "GameCheck.Bag.Drop", GameTest::Flags)
bool FGameCheckBagDrop::RunTest(const FString& Parameters)
{
	FGameTestObjects Objects;
	UItemDefinition* Battery = Objects.Make<UItemDefinition>();
	Battery->StackingType = EItemStackingType::Stackable;
	FGameTestWorld Test;
	if (!Test.Begin(*this))
	{
		return false;
	}
	APawn* Player = Test.AddPlayer();
	UBagScreenSubsystem* Bag = Test.World<UBagScreenSubsystem>();
	if (!Player || !Bag)
	{
		AddError(TEXT("No player or no bag."));
		return false;
	}
	UInventoryComponent* Inventory = FGameTestWorld::AddComponent<UInventoryComponent>(*Player, [](UInventoryComponent& Made) { Made.NumSlots = 4; });
	Inventory->AddItem(Battery, 3);

	const auto PutDown = [&](FName ActionId)
	{
		for (const FBagEntry& Entry : Bag->GatherEntries(*Player))
		{
			if (Entry.Item.Get() == Battery)
			{
				UBagScreenSubsystem::Perform(Entry, ActionId);
				return;
			}
		}
	};
	const auto CountPiles = [&](AItemActor*& OutPile)
	{
		int32 Piles = 0;
		for (TActorIterator<AItemActor> It(Test.GetWorld()); It; ++It)
		{
			if (It->Item == Battery)
			{
				OutPile = *It;
				++Piles;
			}
		}
		return Piles;
	};

	AItemActor* Pile = nullptr;
	PutDown(TEXT("Drop"));
	TestEqual(TEXT("One less in the bag"), Inventory->GetItemCount(Battery), 2);
	TestTrue(TEXT("One on the floor"), CountPiles(Pile) == 1 && Pile && Pile->StackAmount == 1);
	PutDown(TEXT("DropAll"));
	TestEqual(TEXT("None in the bag"), Inventory->GetItemCount(Battery), 0);
	TestTrue(TEXT("Three on the same pile"), CountPiles(Pile) == 1 && Pile && Pile->StackAmount == 3);
	if (Pile)
	{
		IInteractionInterface::Execute_Interact(Pile, Player);
		TestEqual(TEXT("All picked up again"), Inventory->GetItemCount(Battery), 3);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
