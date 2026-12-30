#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

class AActor;
class AWeaponBase;

/** Publishes Event.Weapon.Hit on the event bus (see WeaponSystemTags.h for its contract). */
namespace WeaponHitEvents
{
	/** Damage: what the hit really does; negative = the weapon data's base damage. */
	WEAPONSYSTEM_API void PublishHit(const AWeaponBase* Weapon, AActor* Target, const FVector& ImpactPoint, float Damage = -1.f);

	/** Publishes one of the Event.Weapon.* state events (Fired, Jammed, Broken...). */
	WEAPONSYSTEM_API void PublishState(const AWeaponBase* Weapon, const FGameplayTag& EventTag, float Magnitude = 0.f);
}
