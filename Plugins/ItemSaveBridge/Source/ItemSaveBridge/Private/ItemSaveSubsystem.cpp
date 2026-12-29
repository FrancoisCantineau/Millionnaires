#include "ItemSaveSubsystem.h"

#include "ItemActor.h"
#include "ItemDefinition.h"

UItemSaveSubsystem::UItemSaveSubsystem()
{
	RecordKey = TEXT("WorldItems");
	TrackedClass = AItemActor::StaticClass();
	bRecreateSpawned = true;
}

FInstancedStruct UItemSaveSubsystem::CaptureActor(const AActor& Actor) const
{
	const AItemActor* ItemActor = CastChecked<AItemActor>(&Actor);
	FItemActorSaveData Data;
	Data.Item = ItemActor->Item.Get();
	Data.Amount = ItemActor->StackAmount;
	return FInstancedStruct::Make(Data);
}

void UItemSaveSubsystem::RestoreActor(AActor& Actor, const FInstancedStruct& State)
{
	const FItemActorSaveData* Data = State.GetPtr<FItemActorSaveData>();
	if (UItemDefinition* Item = Data ? Data->Item.LoadSynchronous() : nullptr)
	{
		CastChecked<AItemActor>(&Actor)->InitializeItem(Item, Data->Amount);
	}
}
