#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionInterface.h"
#include "ItemActor.generated.h"

class UItemDefinition;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnItemPickedUp, AItemActor*, Item, AActor*, Picker);

/**
 * An item lying in the world. Interacting with it puts it in the interactor's inventories
 * (UInventoryFunctionLibrary::AddItemToActor: specialized pockets first, then general bags).
 * Whatever does not fit stays on the ground.
 */
UCLASS(Blueprintable, BlueprintType)
class ITEMSYSTEM_API AItemActor : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	AItemActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	/** What this pickup gives. Its WorldMesh is shown automatically. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	TObjectPtr<UItemDefinition> Item;

	/** How many units this pickup gives. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ClampMin = "1"))
	int32 StackAmount = 1;

	/** Fired when at least one unit was picked up (before the actor is destroyed, if emptied). */
	UPROPERTY(BlueprintAssignable, Category = "Item")
	FOnItemPickedUp OnPickedUp;

	/** For spawned drops: set what this pickup gives. */
	UFUNCTION(BlueprintCallable, Category = "Item")
	void InitializeItem(UItemDefinition* InItem, int32 InStackAmount);

	//~ IInteractionInterface
	virtual FText GetInteractionDisplayName_Implementation() const override;
	virtual void Interact_Implementation(AActor* InteractingActor) override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Shows Item's WorldMesh, if any (keeps the mesh set on the component otherwise). */
	void SetupMesh();
};
