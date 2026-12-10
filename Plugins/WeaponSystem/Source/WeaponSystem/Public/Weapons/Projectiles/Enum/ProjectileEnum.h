#pragma once

#include "CoreMinimal.h"
#include "ProjectileEnum.generated.h"

UENUM(BlueprintType)
enum class EProjectileType : uint8
{
	Simple UMETA(DisplayName = "Simple"),
	Explosive UMETA(DisplayName = "Explosive"),
};