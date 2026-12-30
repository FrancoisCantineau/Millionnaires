#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CreatureNestLibrary.generated.h"

/** Blueprint helpers for anything that hurts nests (grenades, fuel fires, flares, bridges). */
UCLASS()
class CREATURENESTS_API UCreatureNestLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Hurts every nest actor within Radius of Origin. bFalloff: full damage at the centre, a quarter
	 * at the edge. bNeedSight: walls protect (one trace per nest). Returns how many nests were hit.
	 */
	UFUNCTION(BlueprintCallable, Category = "Creature Nests", meta = (WorldContext = "WorldContextObject"))
	static int32 DamageNestsInRadius(const UObject* WorldContextObject, FVector Origin, float Radius, float Amount, FGameplayTag DamageKind,
		AActor* Instigator = nullptr, bool bFalloff = true, bool bNeedSight = false);
};
