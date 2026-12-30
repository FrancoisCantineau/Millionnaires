#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionInterface.h"
#include "ItemActor.generated.h"

class UItemDefinition;
class USphereComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnItemPickedUp, AItemActor*, Item, AActor*, Picker);

/**
 * An item lying in the world. Interacting with it puts it in the interactor's inventories
 * (UInventoryFunctionLibrary::AddItemToActor: specialized pockets first, then general bags).
 * Whatever does not fit stays on the ground, and Event.Item.NoRoom is published (Sender = this, Instigator = picker).
 */
UCLASS(Blueprintable, BlueprintType)
class ITEMSYSTEM_API AItemActor : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	AItemActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	/** Catches the interaction trace around the mesh of the settings (Item System), which may have no collision. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<USphereComponent> Grip;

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

	/**
	 * Puts Amount units of Item on the floor in front of Holder (not behind a wall), on the pile of the same item
	 * already lying there if there is one. Does not touch any inventory.
	 * Publishes Event.Item.Dropped (Sender = the item, Instigator = Holder). Null if nothing could be put down.
	 */
	UFUNCTION(BlueprintCallable, Category = "Item")
	static AItemActor* DropInFrontOf(AActor* Holder, UItemDefinition* InItem, int32 Amount = 1);

	//~ IInteractionInterface
	virtual FText GetInteractionDisplayName_Implementation() const override;
	virtual void Interact_Implementation(AActor* InteractingActor) override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Shows Item's WorldMesh, else the mesh set on the component, else the one of the settings. */
	void SetupMesh();
};
