#pragma once

#include "CoreMinimal.h"
#include "Map/Light/LightBase.h"
#include "ShipLamp.generated.h"

class USpotLightComponent;
class UPointLightComponent;

/**
 * Ship lamp with its light built in: a spot under the lamp mesh, already wired to ALightBase
 * (flicker, power cuts, emergency mode). Set the mesh, the spot's intensity / colour / radius
 * on the instance, and ZoneType / Floor / LampConfigAsset like any ALightBase.
 */
UCLASS(Blueprintable)
class SHIPWORLD_API AShipSpotLamp : public ALightBase
{
	GENERATED_BODY()

public:
	AShipSpotLamp();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Light")
	TObjectPtr<USpotLightComponent> Spot;
};

/** Same as AShipSpotLamp with an omnidirectional light (cabins, wall lamps, emergency beacons). */
UCLASS(Blueprintable)
class SHIPWORLD_API AShipPointLamp : public ALightBase
{
	GENERATED_BODY()

public:
	AShipPointLamp();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Light")
	TObjectPtr<UPointLightComponent> Point;
};
