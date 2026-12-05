#pragma once

#include "CoreMinimal.h"

class AActor;
class UAbilitySystemComponent;
class UCharacterDefinition;
class UDeathHandlerComponent;
struct FAbilityInfosStruct;

/**
 * GAS setup shared by AMillionnairesCharacter (player) and ABaseCharacter (enemies).
 * This code used to be copy-pasted in both classes; keep it in one place.
 */
struct MILLIONNAIRES_API FCharacterGASSetup
{
	/** Applies the definition's InitAttributesEffect (health current/max via SetByCaller). Returns true if applied. */
	static bool InitAttributes(UAbilitySystemComponent* ASC, const UCharacterDefinition* Definition, UObject* SourceObject);

	/** Grants the definition's active abilities and fills OutSorted by priority. */
	static void GiveAbilities(UAbilitySystemComponent* ASC, const UCharacterDefinition* Definition, UObject* SourceObject, TArray<FAbilityInfosStruct>& OutSorted);

	/** Reaction to the State.Dead tag: finds the DeathHandlerComponent (added in Blueprint) and runs it. */
	static void HandleDeadTag(AActor* Owner, UDeathHandlerComponent*& CachedHandler, int32 NewCount);
};
