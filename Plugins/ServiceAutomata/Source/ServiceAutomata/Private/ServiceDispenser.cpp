#include "ServiceDispenser.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "ServiceAutomatonComponent.h"

AServiceDispenser::AServiceDispenser()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(Root);
	BodyMesh->SetCollisionProfileName(TEXT("BlockAll"));

	Service = CreateDefaultSubobject<UServiceAutomatonComponent>(TEXT("Service"));

	StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
	StatusLight->SetupAttachment(Root);
	StatusLight->SetRelativeLocation(FVector(30.f, 0.f, 150.f));
	StatusLight->SetMobility(EComponentMobility::Movable);
	StatusLight->SetIntensity(300.f);
	StatusLight->SetAttenuationRadius(150.f);
	StatusLight->SetCastShadows(false);
	StatusLight->ComponentTags.Add(TEXT("ServiceLight"));

	ScreenText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ScreenText"));
	ScreenText->SetupAttachment(Root);
	ScreenText->SetRelativeLocation(FVector(31.f, 0.f, 140.f));
	ScreenText->SetHorizontalAlignment(EHTA_Center);
	ScreenText->SetVerticalAlignment(EVRTA_TextCenter);
	ScreenText->SetWorldSize(5.f);
	ScreenText->SetTextRenderColor(FColor(140, 210, 255));
	ScreenText->ComponentTags.Add(TEXT("ServiceSpeech"));
}

void AServiceDispenser::Interact_Implementation(AActor* Interactor)
{
	if (Service)
	{
		IInteractionInterface::Execute_Interact(Service, Interactor);
	}
}

FText AServiceDispenser::GetInteractionDisplayName_Implementation() const
{
	return Service ? IInteractionInterface::Execute_GetInteractionDisplayName(Service) : FText::GetEmpty();
}
