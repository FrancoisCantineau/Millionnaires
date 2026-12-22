#pragma once

#include "CoreMinimal.h"

class AActor;
class AWeaponBase;

/** Publishes Event.Weapon.Hit on the event bus (see WeaponSystemTags.h for its contract). */
namespace WeaponHitEvents
{
	WEAPONSYSTEM_API void PublishHit(const AWeaponBase* Weapon, AActor* Target, const FVector& ImpactPoint);
}
