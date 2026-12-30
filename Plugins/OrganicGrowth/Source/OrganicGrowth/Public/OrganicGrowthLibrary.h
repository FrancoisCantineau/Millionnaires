#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "OrganicGrowthTypes.h"
#include "OrganicGrowthLibrary.generated.h"

/** Blueprint helpers for Organic Growth (weapons, scripts, UI). */
UCLASS()
class ORGANICGROWTH_API UOrganicGrowthLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Hurts every growth component of Target (an obstruction, a heart). Returns the damage taken
	 *  (0 = Target is not growth, or nothing to hurt). */
	UFUNCTION(BlueprintCallable, Category = "Organic Growth", meta = (Categories = "Growth.Damage"))
	static float ApplyGrowthDamage(AActor* Target, float Damage, FGameplayTag Kind, AActor* DamageInstigator = nullptr);

	/** True if Target carries growth that is grown and not cleared. */
	UFUNCTION(BlueprintPure, Category = "Organic Growth")
	static bool IsGrowth(const AActor* Target);

	/** Level (0..1) of Zone. */
	UFUNCTION(BlueprintPure, Category = "Organic Growth", meta = (WorldContext = "WorldContextObject"))
	static float GetGrowthLevel(const UObject* WorldContextObject, FGameplayTag Zone);

	UFUNCTION(BlueprintPure, Category = "Organic Growth", meta = (WorldContext = "WorldContextObject"))
	static EGrowthStage GetGrowthStage(const UObject* WorldContextObject, FGameplayTag Zone);
};
