#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BagScreenSubsystem.h"
#include "GameFramework/Pawn.h"
#include "InventoryComponent.h"
#include "ItemDefinition.h"
#include "Testing/GameTestWorld.h"

/** What is carried, slot by slot; what bridges add comes first; an action does nothing once its item is gone. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckBagList, "GameCheck.Bag.List", GameTest::Flags)
bool FGameCheckBagList::RunTest(const FString& Parameters)
{
	FGameTestObjects Objects;
	UItemDefinition* Ration = Objects.Make<UItemDefinition>();
	Ration->StackingType = EItemStackingType::Stackable;
	Ration->MaxStackSize = 5;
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
	Inventory->AddItem(Ration, 7);

	// Only this test speaks: the bridges of the game have their own.
	Bag->OnGather.Clear();
	Bag->OnDescribe.Clear();
	int32 Runs = 0;
	Bag->OnGather.AddLambda([Player](AActor&, TArray<FBagEntry>& Entries)
	{
		Entries.AddDefaulted_GetRef().Thing = Player;
	});
	Bag->OnDescribe.AddLambda([&Runs](AActor&, FBagEntry& Entry)
	{
		FBagAction& Last = Entry.Actions.AddDefaulted_GetRef();
		Last.Id = TEXT("Last");
		Last.Order = 9;
		FBagAction& First = Entry.Actions.AddDefaulted_GetRef();
		First.Id = TEXT("First");
		First.Run = [&Runs]() { ++Runs; return FText::GetEmpty(); };
	});

	const TArray<FBagEntry> Entries = Bag->GatherEntries(*Player);
	TestEqual(TEXT("One thing added, two piles"), Entries.Num(), 3);
	if (Entries.Num() == 3)
	{
		TestTrue(TEXT("What was added comes first"), Entries[0].Thing.Get() == Player);
		TestTrue(TEXT("Five, then two"), Entries[1].Quantity == 5 && Entries[2].Quantity == 2);
		TestTrue(TEXT("Actions in order"), Entries[1].Actions.Num() == 2 && Entries[1].Actions[0].Id == TEXT("First"));
		UBagScreenSubsystem::Perform(Entries[2], TEXT("First"));
		TestEqual(TEXT("Done"), Runs, 1);
		Inventory->ClearSlot(Entries[2].SlotIndex);
		UBagScreenSubsystem::Perform(Entries[2], TEXT("First"));
		TestEqual(TEXT("Gone meanwhile: nothing happens"), Runs, 1);
	}
	int32 Used = 0;
	int32 Total = 0;
	UBagScreenSubsystem::CountSlots(*Player, Used, Total);
	TestTrue(TEXT("One slot taken out of four"), Used == 1 && Total == 4);
	Bag->OnGather.Clear();
	Bag->OnDescribe.Clear();
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
