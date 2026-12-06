#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "GameplayAbilitySystem/Data/AbilityInfosStruct.h"
#include "AbilityListOwner.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UAbilityListOwner : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implemented (in C++) by characters that own a priority-sorted list of GAS abilities,
 * as filled by FCharacterGASSetup::GiveAbilities. Lets AI tasks pick an ability without
 * knowing the game's character class.
 */
class COMBATCORE_API IAbilityListOwner
{
	GENERATED_BODY()

public:
	/** Abilities granted to this character, sorted by priority (lowest value first). */
	virtual const TArray<FAbilityInfosStruct>& GetSortedAbilities() const = 0;
};
