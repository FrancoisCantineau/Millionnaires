#include "DispatchUpgradeExtension.h"

#include "Dispatch/Core/DispatchSubsystem.h"
#include "Engine/GameInstance.h"
#include "ItemDefinition.h"
#include "UpgradeItemFragments.h"
#include "UpgradeSubsystem.h"

UDispatchSubsystem* UDispatchUpgradeExtension::GetDispatch() const
{
	const UUpgradeSubsystem* Upgrades = GetSubsystem();
	const UGameInstance* GameInstance = Upgrades ? Upgrades->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UDispatchSubsystem>() : nullptr;
}

int32 UDispatchUpgradeExtension::CountStockMaterial(const UItemDefinition* Item, const AActor* User, const AActor* Station) const
{
	const UUpgradeMaterialFragment* Material = Item ? Item->FindFragment<UUpgradeMaterialFragment>() : nullptr;
	const UDispatchSubsystem* Dispatch = GetDispatch();
	if (!Material || !Material->StockResource.IsValid() || !Dispatch || Material->StockUnitsPerItem <= 0.f)
	{
		return 0;
	}
	return FMath::FloorToInt(Dispatch->GetStockpileAmount(Material->StockResource) / Material->StockUnitsPerItem + KINDA_SMALL_NUMBER);
}

int32 UDispatchUpgradeExtension::TakeStockMaterial(const UItemDefinition* Item, int32 Count, AActor* User, AActor* Station)
{
	const int32 Available = FMath::Min(Count, CountStockMaterial(Item, User, Station));
	UDispatchSubsystem* Dispatch = GetDispatch();
	if (Available <= 0 || !Dispatch)
	{
		return 0;
	}
	const UUpgradeMaterialFragment* Material = Item->FindFragment<UUpgradeMaterialFragment>();
	const float Taken = Dispatch->TakeFromStockpile(Material->StockResource, Available * Material->StockUnitsPerItem);
	return FMath::FloorToInt(Taken / Material->StockUnitsPerItem + KINDA_SMALL_NUMBER);
}
