/*
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Class: "InstantAttackModeComponent" Source
 * Notes: One attack per trigger pull (or a stream at the fire rate when the weapon is full auto).
 *        Fire rate and full auto live in UAttackModeComponentBase.
 */

#include "Weapons/Components/Attack/InstantAttackModeComponent.h"

void UInstantAttackModeComponent::Attack()
{
	Super::Attack();
}
