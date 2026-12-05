// HealthLibrary.h
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "HealthLibrary.generated.h"

class AActor;

/**
 * Single entry point to read or change an actor's health.
 *
 * Health lives in the Gameplay Ability System only (UBaseAttributeSet::Health / MaxHealth).
 * Gameplay code (consumables, AI conditions, debug commands) goes through these functions
 * instead of UCharacterStatsComponent, whose health values are no longer updated by damage.
 */
UCLASS()
class MILLIONNAIRES_API UHealthLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Reads current and max health from the actor's ability system. False if the actor has no health attributes. */
	UFUNCTION(BlueprintPure, Category = "Health")
	static bool GetHealth(AActor* Actor, float& OutCurrent, float& OutMax);

	/** Current health as a percentage of max health (0 to 100). 0 if the actor has no health attributes. */
	UFUNCTION(BlueprintPure, Category = "Health")
	static float GetHealthPercent(AActor* Actor);

	/**
	 * Adds Delta to the actor's health (negative = damage), clamped between 0 and max health.
	 * Weapons keep using gameplay effects; this is for direct changes such as healing items.
	 * False if the actor has no health attributes.
	 */
	UFUNCTION(BlueprintCallable, Category = "Health")
	static bool ModifyHealth(AActor* Actor, float Delta);
};
