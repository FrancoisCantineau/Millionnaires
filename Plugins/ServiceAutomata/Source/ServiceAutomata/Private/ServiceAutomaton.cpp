#include "ServiceAutomaton.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ServiceAutomatonComponent.h"

namespace ServiceActorsPrivate
{
	UPointLightComponent* MakeStatusLight(AActor* Owner, USceneComponent* Parent, const FVector& Location)
	{
		UPointLightComponent* Light = Owner->CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
		Light->SetupAttachment(Parent);
		Light->SetRelativeLocation(Location);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensity(400.f);
		Light->SetAttenuationRadius(180.f);
		Light->SetCastShadows(false);
		Light->ComponentTags.Add(TEXT("ServiceLight"));
		return Light;
	}

	UTextRenderComponent* MakeSpeechText(AActor* Owner, const TCHAR* Name, USceneComponent* Parent, const FVector& Location)
	{
		UTextRenderComponent* Text = Owner->CreateDefaultSubobject<UTextRenderComponent>(Name);
		Text->SetupAttachment(Parent);
		Text->SetRelativeLocation(Location);
		Text->SetHorizontalAlignment(EHTA_Center);
		Text->SetVerticalAlignment(EVRTA_TextCenter);
		Text->SetWorldSize(6.f);
		Text->SetTextRenderColor(FColor(140, 210, 255));
		Text->ComponentTags.Add(TEXT("ServiceSpeech"));
		return Text;
	}
}

AServiceAutomaton::AServiceAutomaton(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->bOrientRotationToMovement = true;
		Movement->RotationRate = FRotator(0.f, 300.f, 0.f);
		Movement->MaxWalkSpeed = 160.f; // a calm robot
	}
	// The interaction trace (visibility) must hit the robot.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetCanEverAffectNavigation(false);

	StatusLight = ServiceActorsPrivate::MakeStatusLight(this, GetCapsuleComponent(), FVector(25.f, 0.f, 55.f));
	SpeechText = ServiceActorsPrivate::MakeSpeechText(this, TEXT("SpeechText"), GetCapsuleComponent(), FVector(30.f, 0.f, 75.f));

	Service = CreateDefaultSubobject<UServiceAutomatonComponent>(TEXT("Service"));
}

void AServiceAutomaton::Interact_Implementation(AActor* Interactor)
{
	if (Service)
	{
		IInteractionInterface::Execute_Interact(Service, Interactor);
	}
}

FText AServiceAutomaton::GetInteractionDisplayName_Implementation() const
{
	return Service ? IInteractionInterface::Execute_GetInteractionDisplayName(Service) : FText::GetEmpty();
}
