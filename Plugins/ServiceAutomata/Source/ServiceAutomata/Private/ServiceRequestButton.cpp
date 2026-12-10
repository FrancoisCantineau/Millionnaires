#include "ServiceRequestButton.h"

#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "ServiceAutomatonComponent.h"
#include "ServiceAutomatonProfile.h"
#include "ServiceSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "ServiceRequestButton"

UServiceRequestButtonComponent::UServiceRequestButtonComponent()
{
	// Only the interaction trace (visibility) sees it: nothing collides with it.
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetCollisionResponseToAllChannels(ECR_Ignore);
	SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	SetHiddenInGame(true);
	InitBoxExtent(FVector(3.f, 6.f, 4.f));
}

UServiceAutomatonComponent* UServiceRequestButtonComponent::ResolveAutomaton() const
{
	if (Automaton)
	{
		return Automaton->FindComponentByClass<UServiceAutomatonComponent>();
	}
	if (const AActor* Owner = GetOwner())
	{
		if (UServiceAutomatonComponent* Own = Owner->FindComponentByClass<UServiceAutomatonComponent>())
		{
			return Own;
		}
	}
	const UServiceSubsystem* Service = UServiceSubsystem::Get(this);
	return Service ? Service->FindAutomaton(Role, GetComponentLocation(), /*bPoweredOnly*/ true) : nullptr;
}

void UServiceRequestButtonComponent::Interact_Implementation(AActor* Interactor)
{
	if (PressSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PressSound, GetComponentLocation());
	}
	if (UServiceAutomatonComponent* Target = ResolveAutomaton())
	{
		Target->RequestService(RequestId, Interactor);
	}
}

FText UServiceRequestButtonComponent::GetInteractionDisplayName_Implementation() const
{
	const UServiceAutomatonComponent* Target = ResolveAutomaton();
	FText Name = Label;
	if (Name.IsEmpty() && Target && Target->Profile)
	{
		if (const FServiceRequest* Request = Target->Profile->FindRequest(RequestId))
		{
			Name = Request->DisplayName;
		}
	}
	if (Name.IsEmpty())
	{
		Name = FText::FromName(RequestId);
	}
	if (!Target)
	{
		return FText::Format(GameText::Get(TEXT("Service.Button.NoAnswer"), LOCTEXT("NoAnswer", "{0} (no answer)")), Name);
	}
	const FText Reason = Target->GetUnavailableReason(RequestId);
	if (!Reason.IsEmpty())
	{
		return FText::Format(GameText::Get(TEXT("Service.Button.Unavailable"), LOCTEXT("Unavailable", "{0} ({1})")), Name, Reason);
	}
	return Name;
}

AServiceCallPanel::AServiceCallPanel()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	// The art comes from a Blueprint child: no default mesh.
	PanelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PanelMesh"));
	PanelMesh->SetupAttachment(Root);
	PanelMesh->SetCollisionProfileName(TEXT("BlockAll"));

	Button = CreateDefaultSubobject<UServiceRequestButtonComponent>(TEXT("Button"));
	Button->SetupAttachment(Root);
	Button->SetRelativeLocation(FVector(3.f, 0.f, 0.f));
}

#undef LOCTEXT_NAMESPACE
