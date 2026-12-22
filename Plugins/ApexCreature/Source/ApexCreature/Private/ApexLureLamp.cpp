#include "ApexLureLamp.h"

#include "ApexLureComponent.h"
#include "Text/GameTextSettings.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "ApexLureLamp"

AApexLureLamp::AApexLureLamp()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetRelativeScale3D(FVector(0.25f, 0.25f, 1.2f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Cylinder.Succeeded())
	{
		Mesh->SetStaticMesh(Cylinder.Object);
	}

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
	Light->SetAttenuationRadius(1200.f);
	Light->SetLightColor(FLinearColor(1.f, 0.85f, 0.6f));
	Light->SetVisibility(false);

	Lure = CreateDefaultSubobject<UApexLureComponent>(TEXT("Lure"));
}

void AApexLureLamp::BeginPlay()
{
	Super::BeginPlay();
	Lure->OnDrained.AddDynamic(this, &AApexLureLamp::HandleDrained);
	SetOn(bStartOn);
}

void AApexLureLamp::SetOn(bool bNewOn)
{
	bOn = bNewOn && Lure->Charge > 0.f;
	Refresh();
}

void AApexLureLamp::HandleDrained(float ChargeLeft)
{
	if (ChargeLeft <= 0.f)
	{
		bOn = false;
	}
	Refresh();
}

void AApexLureLamp::Refresh()
{
	Lure->SetLureActive(bOn);
	Light->SetVisibility(bOn);
	Light->SetIntensity(FullIntensity * FMath::Max(Lure->Charge, 0.1f));
}

void AApexLureLamp::Interact_Implementation(AActor* Interactor)
{
	SetOn(!bOn);
}

FText AApexLureLamp::GetInteractionDisplayName_Implementation() const
{
	if (Lure->Charge <= 0.f)
	{
		return GameText::Get(TEXT("ApexCreature.Lamp.Empty"), LOCTEXT("Empty", "Dead work lamp"));
	}
	return bOn ? GameText::Get(TEXT("ApexCreature.Lamp.Off"), LOCTEXT("Off", "Switch the work lamp off"))
		: GameText::Get(TEXT("ApexCreature.Lamp.On"), LOCTEXT("On", "Switch the work lamp on"));
}

#undef LOCTEXT_NAMESPACE
