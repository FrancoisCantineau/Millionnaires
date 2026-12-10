#pragma once

#include "CoreMinimal.h"
#include "UpgradeExtension.h"
#include "ShopUpgradeExtension.generated.h"

/**
 * Money for upgrade prices: the payer's wallet (every currency item of ShopSystem). Overpaid value comes
 * back as the smallest coin the payer held. An empty currency tag means Currency.Credits.
 */
UCLASS()
class SHOPUPGRADESBRIDGE_API UShopUpgradeExtension : public UUpgradeExtension
{
	GENERATED_BODY()

public:
	virtual bool GetCurrencyBalance(const AActor* Payer, FGameplayTag Currency, int32& OutBalance) const override;
	virtual bool SpendCurrency(AActor* Payer, FGameplayTag Currency, int32 Amount) override;
};
