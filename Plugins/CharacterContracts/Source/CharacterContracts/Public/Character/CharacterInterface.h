#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "GameplayTagContainer.h"
#include "CharacterInterface.generated.h"

/**
 * Context passed to consumable effects
 */

UINTERFACE(MinimalAPI, Blueprintable)
class UCharacterInterface : public UInterface
{
	GENERATED_BODY()
};

/** State tags on a character (add, remove, query), so systems can mark and read states without knowing the character class. */
class CHARACTERCONTRACTS_API ICharacterInterface
{
	GENERATED_BODY()

public:


    UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void AddStateTag(FGameplayTag StateTag);
	
	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void RemoveStateTag(FGameplayTag StateTag) ;
	
	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	bool HasStateTag(FGameplayTag StateTag);
   
};
