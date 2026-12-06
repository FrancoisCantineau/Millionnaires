#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"

class AActor;
class UAbilitySystemComponent;
class UDeathHandlerComponent;
class UGameplayEffect;
struct FAbilityInfosStruct;

/**
 * GAS setup shared by every character class (player, enemies...).
 * Takes plain data so any game can feed it from its own character asset.
 */
struct COMBATCORE_API FCharacterGASSetup
{
	/** Applies InitEffect with Data.Base.Health.Current / Data.Base.Health.Max set by caller to MaxHealth. Returns true if applied. */
	static bool InitAttributes(UAbilitySystemComponent* ASC, TSubclassOf<UGameplayEffect> InitEffect, float MaxHealth, UObject* SourceObject);

	/** Grants the active abilities of the list and fills OutSorted by priority. */
	static void GiveAbilities(UAbilitySystemComponent* ASC, const TArray<FAbilityInfosStruct>& Abilities, UObject* SourceObject, TArray<FAbilityInfosStruct>& OutSorted);

	/** Reaction to the State.Dead tag: finds the DeathHandlerComponent (added in Blueprint) and runs it. */
	static void HandleDeadTag(AActor* Owner, UDeathHandlerComponent*& CachedHandler, int32 NewCount);
};
