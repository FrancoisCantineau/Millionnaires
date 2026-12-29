#include "RepairPointsInventoryBridge.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "RepairPointsSubsystem.h"

bool URepairPointsInventoryBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void URepairPointsInventoryBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (URepairPointsSubsystem* Points = InWorld.GetSubsystem<URepairPointsSubsystem>())
	{
		Points->CountParts.BindUObject(this, &URepairPointsInventoryBridge::CountParts);
		Points->TakeParts.BindUObject(this, &URepairPointsInventoryBridge::TakeParts);
	}
}

void URepairPointsInventoryBridge::Deinitialize()
{
	if (URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(GetWorld()))
	{
		Points->CountParts.Unbind();
		Points->TakeParts.Unbind();
	}
	Super::Deinitialize();
}

TArray<UInventoryComponent*> URepairPointsInventoryBridge::GetInventories(const AActor* Worker)
{
	TArray<UInventoryComponent*> Inventories = UInventoryFunctionLibrary::GetActorInventories(Worker);
	const APawn* Pawn = Cast<APawn>(Worker);
	if (const APlayerState* PlayerState = Pawn ? Pawn->GetPlayerState() : nullptr)
	{
		Inventories.Append(UInventoryFunctionLibrary::GetActorInventories(PlayerState));
	}
	return Inventories;
}

int32 URepairPointsInventoryBridge::CountParts(const AActor* Worker, UPrimaryDataAsset* Item) const
{
	const UItemDefinition* Definition = Cast<UItemDefinition>(Item);
	int32 Count = 0;
	if (Definition)
	{
		for (const UInventoryComponent* Inventory : GetInventories(Worker))
		{
			Count += Inventory->GetItemCount(Definition);
		}
	}
	return Count;
}

bool URepairPointsInventoryBridge::TakeParts(AActor* Worker, UPrimaryDataAsset* Item, int32 Count) const
{
	UItemDefinition* Definition = Cast<UItemDefinition>(Item);
	if (!Definition || CountParts(Worker, Item) < Count)
	{
		return false;
	}
	int32 Left = Count;
	for (UInventoryComponent* Inventory : GetInventories(Worker))
	{
		if (Left <= 0)
		{
			break;
		}
		Left -= Inventory->RemoveItem(Definition, Left);
	}
	return true;
}
