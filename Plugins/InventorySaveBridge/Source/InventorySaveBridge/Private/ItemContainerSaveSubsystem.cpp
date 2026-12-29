#include "ItemContainerSaveSubsystem.h"

#include "InventoryComponent.h"
#include "ItemContainer.h"

UItemContainerSaveSubsystem::UItemContainerSaveSubsystem()
{
	RecordKey = TEXT("ItemContainers");
	TrackedClass = AItemContainer::StaticClass();
}

FInstancedStruct UItemContainerSaveSubsystem::CaptureActor(const AActor& Actor) const
{
	const AItemContainer* Container = CastChecked<AItemContainer>(&Actor);
	FItemContainerSaveData Data;
	Data.bLocked = Container->bIsLocked;
	if (Container->Inventory)
	{
		Data.Contents.ReadFrom(*Container->Inventory);
	}
	return FInstancedStruct::Make(Data);
}

void UItemContainerSaveSubsystem::RestoreActor(AActor& Actor, const FInstancedStruct& State)
{
	AItemContainer* Container = CastChecked<AItemContainer>(&Actor);
	const FItemContainerSaveData* Data = State.GetPtr<FItemContainerSaveData>();
	if (!Data)
	{
		return;
	}
	Container->Close();
	Container->bIsLocked = Data->bLocked;
	if (Container->Inventory)
	{
		Data->Contents.WriteTo(*Container->Inventory);
	}
}
