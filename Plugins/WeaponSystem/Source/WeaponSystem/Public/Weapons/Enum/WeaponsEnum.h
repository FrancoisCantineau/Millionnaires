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