#include "BodyCarryInteractionComponent.h"

#include "BodyCarrierComponent.h"
#include "CrewMemberComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InteractionComponent.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "BodyCarryInteraction"

UBodyCarryInteractionComponent::UBodyCarryInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FText UBodyCarryInteractionComponent::GetInteractionDisplayName_Implementation() const
{
	const UCrewMemberComponent* Crew = UCrewMemberComponent::Find(GetOwner());
	if (!Crew || !Crew->IsDown())
	{
		return FText::GetEmpty();
	}
	const FText Name = Crew->DisplayName.IsEmpty() ? FText::FromName(Crew->CrewId) : Crew->DisplayName;

	if (const AActor* By = Crew->GetCarrier())
	{
		const UBodyCarrierComponent* Carrier = By->FindComponentByClass<UBodyCarrierComponent>();
		return FText::Format(Carrier && Carrier->IsNearRecoveryPoint()
			? GameText::Get(TEXT("Crew.Prompt.LayOnBed"), LOCTEXT("LayOnBed", "Lay {0} on the bed"))
			: GameText::Get(TEXT("Crew.Prompt.PutDown"), LOCTEXT("PutDown", "Put {0} down")), Name);
	}

	// Hands full already.
	const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	const APawn* Player = PC ? PC->GetPawn() : nullptr;
	const UBodyCarrierComponent* PlayerCarrier = Player ? Player->FindComponentByClass<UBodyCarrierComponent>() : nullptr;
	if (PlayerCarrier && PlayerCarrier->IsCarrying())
	{
		return FText::GetEmpty();
	}
	// Pockets first.
	for (UActorComponent* Other : GetOwner()->GetComponentsByInterface(UInteractionInterface::StaticClass()))
	{
		if (Other && Other != this && !IInteractionInterface::Execute_GetInteractionDisplayName(Other).IsEmpty())
		{
			return FText::GetEmpty();
		}
	}
	return FText::Format(GameText::Get(TEXT("Crew.Prompt.Carry"), LOCTEXT("Carry", "Carry {0}")), Name);
}

void UBodyCarryInteractionComponent::Interact_Implementation(AActor* Interactor)
{
	const UCrewMemberComponent* Crew = UCrewMemberComponent::Find(GetOwner());
	UBodyCarrierComponent* Carrier = Crew && Crew->IsDown() ? UBodyCarrierComponent::FindOrAdd(Interactor) : nullptr;
	if (!Carrier)
	{
		return;
	}
	if (Carrier->GetCarriedBody() == GetOwner())
	{
		Carrier->DropBody(); // on a bed, the body is saved and may be gone after this
		return;
	}
	if (Carrier->PickUpBody(GetOwner()))
	{
		// Out of sight on the shoulder: the prompt to put it down shows when nothing else is in focus.
		if (UInteractionComponent* Interaction = Interactor->FindComponentByClass<UInteractionComponent>())
		{
			Interaction->SetFallbackInteractable(this);
		}
	}
}

#undef LOCTEXT_NAMESPACE
