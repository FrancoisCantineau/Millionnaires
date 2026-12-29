#include "DispatchSupplyLocker.h"

#include "DispatchInventoryBridge.h"
#include "ItemDefinition.h"
#include "Text/GameTextSettings.h"

#include "Components/StaticMeshComponent.h"

#define LOCTEXT_NAMESPACE "DispatchSupplyLocker"

ADispatchSupplyLocker::ADispatchSupplyLocker()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
}

FText ADispatchSupplyLocker::GetInteractionDisplayName_Implementation() const
{
	const int32 Left = UDispatchInventoryLibrary::CountSuppliesLeft(this, Item);
	if (!Item || Left <= 0)
	{
		return GameText::Get(TEXT("SupplyLocker.Prompt.Empty"), LOCTEXT("Empty", "Empty crate"));
	}
	return FText::Format(GameText::Get(TEXT("SupplyLocker.Prompt.Take"), LOCTEXT("Take", "Take: {0} x{1} ({2} left)")),
		Item->DisplayName, FText::AsNumber(FMath::Min(CountPerUse, Left)), FText::AsNumber(Left));
}

void ADispatchSupplyLocker::Interact_Implementation(AActor* Interactor)
{
	UDispatchInventoryLibrary::TakeSupplies(Interactor, Item, CountPerUse);
}

#undef LOCTEXT_NAMESPACE
