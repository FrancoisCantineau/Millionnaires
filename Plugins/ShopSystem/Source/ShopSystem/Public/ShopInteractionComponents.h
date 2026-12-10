#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "InteractionInterface.h"
#include "ShopInteractionComponents.generated.h"

class AShopKiosk;

/**
 * The invisible box around one item of the display case. Looking at it shows its price;
 * using it asks the kiosk to buy it. Created by AShopKiosk, one per offer.
 */
UCLASS(ClassGroup = (Shop))
class SHOPSYSTEM_API UShopSlotComponent : public UBoxComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	UShopSlotComponent();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shop")
	int32 OfferIndex = INDEX_NONE;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;
};

/** The delivery hatch: take what the arm dropped. */
UCLASS(ClassGroup = (Shop), meta = (BlueprintSpawnableComponent))
class SHOPSYSTEM_API UShopHatchComponent : public UBoxComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	UShopHatchComponent();

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;
};
