#pragma once

#include "CoreMinimal.h"
#include "GameFramework/DamageType.h"
#include "GameplayTagContainer.h"
#include "CreatureNestDamageType.generated.h"

/**
 * Engine damage type that says what kind of harm it is for nests. Give it (or a Blueprint child)
 * to Apply Damage / Apply Radial Damage: a flamethrower with Nest.Damage.Fire burns nests.
 * Without it, point damage counts as Nest.Damage.Impact and radial damage as Nest.Damage.Explosion.
 */
UCLASS(Blueprintable)
class CREATURENESTS_API UCreatureNestDamageType : public UDamageType
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nest", meta = (Categories = "Nest.Damage"))
	FGameplayTag NestDamageKind;
};
