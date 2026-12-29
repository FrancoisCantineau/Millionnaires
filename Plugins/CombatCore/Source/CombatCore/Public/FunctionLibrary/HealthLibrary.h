// HealthLibrary.h
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "HealthLibrary.generated.h"

class AActor;

/** Asked by ChangeHealth: listeners multiply Multiplier (toughness, a gift for bandages). Delta < 0 = damage. */
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnScaleHealthChange, AActor* /*Actor*/, float /*Delta*/, float& /*Multiplier*/);

/**
 * Single entry point to read or change an actor's health.
 *
 * Health lives in the Gameplay Ability System only (UBaseAttributeSet::Health / MaxHealth).
 * Gameplay code (consumables, AI conditions, debug commands) goes through these functions
 * instead of UCharacterStatsComponent, whose health values are no longer updated by damage.
 */
UCLASS()
class COMBATCORE_API UHealthLibrary : public UBlueprintFunctionLibrary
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

	/**
	 * Something happens to the actor: a bite, a fall, a medkit. Like ModifyHealth, but who the actor is
	 * counts (OnScaleHealthChange). Use ModifyHealth to set a health (save, wake up, debug).
	 */
	UFUNCTION(BlueprintCallable, Category = "Health")
	static bool ChangeHealth(AActor* Actor, float Delta);

	/** Game thread. */
	static FOnScaleHealthChange OnScaleHealthChange;
};
