/* 
* Millionaire Project, 2025
 * Created by:  "Francois"
 * Last Updated by: "Francois"
 * Class: "AttackModeComponentBase" Header
 * Notes: Enum to handle different weapon types. 
 */

#pragma once

#include "CoreMinimal.h"
#include "WeaponsEnum.generated.h"

UENUM(BlueprintType)
enum class EWeaponType : uint8
{
    Melee UMETA(DisplayName = "Melee"),
    Ranged UMETA(DisplayName = "Ranged")
};

UENUM(BlueprintType)
enum class EAttackAreaType : uint8
{
	Single,
	Sphere,
	Cone
};

/** How the trigger of a data weapon works (UWeaponData::TriggerMode). */
UENUM(BlueprintType)
enum class EWeaponTriggerMode : uint8
{
	/** One attack per press (or a stream with Full Auto). */
	Instant,
	/** Burst Count attacks per press. */
	Burst,
	/** Hold, then release: the longer, the harder. */
	Charge
};
