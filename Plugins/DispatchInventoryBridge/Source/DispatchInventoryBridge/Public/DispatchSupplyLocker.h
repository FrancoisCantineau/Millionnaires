#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionInterface.h"
#include "DispatchSupplyLocker.generated.h"

class UItemDefinition;
class UStaticMeshComponent;

/**
 * A crate of the control room, placed by hand (give it a mesh): it hands out one kind of item from the
 * Dispatch stores. With rounds in it, the ammunition the crew brings back from its expeditions ends up in the
 * player's pockets; what the player takes, the stores no longer have.
 */
UCLASS(Blueprintable)
class DISPATCHINVENTORYBRIDGE_API ADispatchSupplyLocker : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	ADispatchSupplyLocker();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dispatch")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** An item with a Dispatch Supply fragment. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch")
	TObjectPtr<UItemDefinition> Item = nullptr;

	/** At most, each time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch", meta = (ClampMin = "1"))
	int32 CountPerUse = 5;

	//~ IInteractionInterface
	virtual FText GetInteractionDisplayName_Implementation() const override;
	virtual void Interact_Implementation(AActor* Interactor) override;
};
