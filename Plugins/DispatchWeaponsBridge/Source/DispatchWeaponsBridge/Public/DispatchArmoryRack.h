#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionInterface.h"
#include "DispatchArmoryRack.generated.h"

class UStaticMeshComponent;

/**
 * The weapon rack of the control room, placed by hand (give it a mesh). Weapon in hand: using it hangs the
 * weapon there, and the crew can leave with it. Empty hands: it gives the armory weapon in the best condition.
 */
UCLASS(Blueprintable)
class DISPATCHWEAPONSBRIDGE_API ADispatchArmoryRack : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	ADispatchArmoryRack();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armory")
	TObjectPtr<UStaticMeshComponent> Mesh;

	//~ IInteractionInterface
	virtual FText GetInteractionDisplayName_Implementation() const override;
	virtual void Interact_Implementation(AActor* Interactor) override;
};
