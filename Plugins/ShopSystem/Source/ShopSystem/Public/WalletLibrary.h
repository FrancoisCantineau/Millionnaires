#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "WalletLibrary.generated.h"

class AActor;
class UItemDefinition;

/**
 * Money helpers over the actor's inventories (every item with a Currency fragment of the given
 * currency counts). Empty CurrencyTag = Currency.Credits.
 */
UCLASS()
class SHOPSYSTEM_API UWalletLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Wallet")
	static int32 GetBalance(const AActor* Actor, FGameplayTag CurrencyTag);

	UFUNCTION(BlueprintPure, Category = "Wallet")
	static bool CanAfford(const AActor* Actor, int32 Amount, FGameplayTag CurrencyTag);

	/** Removes at least Amount (smallest units first). Overpaid value comes back as ChangeItem
	 *  (if any). False and nothing removed if the actor cannot afford it. */
	UFUNCTION(BlueprintCallable, Category = "Wallet")
	static bool Spend(AActor* Actor, int32 Amount, FGameplayTag CurrencyTag, UItemDefinition* ChangeItem);

	/** Gives Amount worth of CurrencyItem (rounded down to whole units). Returns the value given. */
	UFUNCTION(BlueprintCallable, Category = "Wallet")
	static int32 Give(AActor* Actor, int32 Amount, UItemDefinition* CurrencyItem);

	/** Value of one unit of Item in CurrencyTag (0 if it is not that money). */
	UFUNCTION(BlueprintPure, Category = "Wallet")
	static int32 GetUnitValue(const UItemDefinition* Item, FGameplayTag CurrencyTag);
};
