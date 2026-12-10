#pragma once

#include "CoreMinimal.h"
#include "UpgradeExtension.h"
#include "DispatchUpgradeExtension.generated.h"

class UDispatchSubsystem;

/**
 * The control room stores (Dispatch stockpile) as a material source for workbenches: a material whose
 * Upgrade Material fragment names a stock resource (Resource.Parts...) also counts the whole units of
 * that resource in the stockpile, and paying takes them from it. Send the crew for parts, then upgrade.
 * Items in your bag are used first.
 */
UCLASS()
class DISPATCHUPGRADESBRIDGE_API UDispatchUpgradeExtension : public UUpgradeExtension
{
	GENERATED_BODY()

public:
	virtual int32 CountStockMaterial(const UItemDefinition* Item, const AActor* User, const AActor* Station) const override;
	virtual int32 TakeStockMaterial(const UItemDefinition* Item, int32 Count, AActor* User, AActor* Station) override;

private:
	UDispatchSubsystem* GetDispatch() const;
};
