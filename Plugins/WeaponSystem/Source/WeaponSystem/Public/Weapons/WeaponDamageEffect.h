#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "WeaponDamageEffect.generated.h"

/** Instant damage of data weapons: CombatCore's damage calculation with the SetByCaller Damage.Calculation. */
UCLASS()
class WEAPONSYSTEM_API UWeaponDamageEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UWeaponDamageEffect();
};
