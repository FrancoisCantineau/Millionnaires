#include "HydroponicsInventoryBridge.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "HydroponicsSubsystem.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"

void UHydroponicsInventoryBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UHydroponicsSubsystem* Hydroponics = Collection.InitializeDependency<UHydroponicsSubsystem>();
	Super::Initialize(Collection);

	Farms = Hydroponics;
	if (Hydroponics)
	{
		Hydroponics->GiveProduce.BindUObject(this, &UHydroponicsInventoryBridge::GiveProduce);
		Hydroponics->CountCompost.BindUObject(this, &UHydroponicsInventoryBridge::CountCompost);
		Hydroponics->TakeCompost.BindUObject(this, &UHydroponicsInventoryBridge::TakeCompost);
	}
}

void UHydroponicsInventoryBridge::Deinitialize()
{
	if (UHydroponicsSubsystem* Hydroponics = Farms.Get())
	{
		Hydroponics->GiveProduce.Unbind();
		Hydroponics->CountCompost.Unbind();
		Hydroponics->TakeCompost.Unbind();
	}
	Farms.Reset();
	Super::Deinitialize();
}

TArray<UInventoryComponent*> UHydroponicsInventoryBridge::GetInventories(const AActor* Worker)
{
	TArray<UInventoryComponent*> Inventories = UInventoryFunctionLibrary::GetActorInventories(Worker);
	const APawn* Pawn = Cast<APawn>(Worker);
	if (const APlayerState* PlayerState = Pawn ? Pawn->GetPlayerState() : nullptr)
	{
		Inventories.Append(UInventoryFunctionLibrary::GetActorInventories(PlayerState));
	}
	return Inventories;
}

int32 UHydroponicsInventoryBridge::GiveProduce(AActor* Harvester, FGameplayTag Produce, int32 Units) const
{
	for (const FHydroProduceItem& Line : GetDefault<UHydroponicsInventorySettings>()->ProduceItems)
	{
		if (!Line.Produce.IsValid() || !Produce.MatchesTag(Line.Produce))
		{
			continue;
		}
		UItemDefinition* Item = Line.Item.LoadSynchronous();
		if (!Item)
		{
			break;
		}
		int32 Given = UInventoryFunctionLibrary::AddItemToActor(Harvester, Item, Units);
		const APawn* Pawn = Cast<APawn>(Harvester);
		APlayerState* PlayerState = Pawn ? Pawn->GetPlayerState() : nullptr;
		if (Given < Units && PlayerState)
		{
			Given += UInventoryFunctionLibrary::AddItemToActor(PlayerState, Item, Units - Given);
		}
		return Given;
	}
	// Nothing to carry it as (settings, missing item): the harvest is not lost, it stays on the bed.
	return 0;
}

float UHydroponicsInventoryBridge::CountCompost(const AActor* Worker) const
{
	float Total = 0.f;
	for (const FHydroCompostItem& Line : GetDefault<UHydroponicsInventorySettings>()->CompostItems)
	{
		if (const UItemDefinition* Item = Line.Item.LoadSynchronous())
		{
			for (const UInventoryComponent* Inventory : GetInventories(Worker))
			{
				Total += Inventory->GetItemCount(Item) * Line.Compost;
			}
		}
	}
	return Total;
}

float UHydroponicsInventoryBridge::TakeCompost(AActor* Worker, float MaxCompost) const
{
	float Taken = 0.f;
	for (const FHydroCompostItem& Line : GetDefault<UHydroponicsInventorySettings>()->CompostItems)
	{
		UItemDefinition* Item = Line.Item.LoadSynchronous();
		if (!Item || Line.Compost <= 0.f)
		{
			continue;
		}
		for (UInventoryComponent* Inventory : GetInventories(Worker))
		{
			// The last one may be worth a little more than needed.
			const int32 Wanted = FMath::CeilToInt((MaxCompost - Taken) / Line.Compost);
			if (Wanted <= 0)
			{
				return Taken;
			}
			Taken += Inventory->RemoveItem(Item, Wanted) * Line.Compost;
		}
	}
	return Taken;
}
