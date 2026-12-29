#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractionInterface.h"
#include "BodyCarryInteractionComponent.generated.h"

/**
 * The interact key on a downed crew member's body: carry it, put it down, lay it on an infirmary bed.
 * Added to every body by UPlayerRecoveryInteractionBridge. While another interactable of the body has
 * something to say (searching its pockets), this one keeps quiet.
 */
UCLASS(ClassGroup = (Player))
class PLAYERRECOVERYINTERACTIONBRIDGE_API UBodyCarryInteractionComponent : public UActorComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	UBodyCarryInteractionComponent();

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;
};
