#include "Map/Light/ShipLamp.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"

AShipSpotLamp::AShipSpotLamp()
{
	LightMesh->SetMobility(EComponentMobility::Movable);
	LightMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LightMesh->SetCastShadow(false);

	Spot = CreateDefaultSubobject<USpotLightComponent>(TEXT("Spot"));
	Spot->SetupAttachment(LightMesh);
	Spot->SetMobility(EComponentMobility::Movable);
	Spot->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f)); // points down
	Spot->SetIntensityUnits(ELightUnits::Candelas);
	Spot->SetIntensity(200.f);
	Spot->SetAttenuationRadius(700.f);
	Spot->SetInnerConeAngle(20.f);
	Spot->SetOuterConeAngle(55.f);
	Spot->SetCastShadows(false);
	Spot->bUseTemperature = true;
	Spot->Temperature = 3800.f;
	LightComponent = Spot;
}

AShipPointLamp::AShipPointLamp()
{
	LightMesh->SetMobility(EComponentMobility::Movable);
	LightMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LightMesh->SetCastShadow(false);

	Point = CreateDefaultSubobject<UPointLightComponent>(TEXT("Point"));
	Point->SetupAttachment(LightMesh);
	Point->SetMobility(EComponentMobility::Movable);
	Point->SetIntensityUnits(ELightUnits::Candelas);
	Point->SetIntensity(60.f);
	Point->SetAttenuationRadius(450.f);
	Point->SetCastShadows(false);
	Point->bUseTemperature = true;
	Point->Temperature = 3200.f;
	LightComponent = Point;
}
