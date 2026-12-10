#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "ServiceSpot.generated.h"

class UArrowComponent;

/**
 * A place service automata go to: behind the counter, in front of the bottle shelf, a patrol
 * point, a locker a porter fills (its owner's inventory), a destination a guide leads to.
 * Add it to any actor (the bar, a locker) or place an AServiceSpot. The automaton stands at
 * the component and faces its forward (X) axis.
 */
UCLASS(ClassGroup = (Service), meta = (BlueprintSpawnableComponent))
class SERVICEAUTOMATA_API UServiceSpotComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	/** Service.Spot.* (child tags are found by their parent: Service.Spot.Destination finds them all). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service", meta = (Categories = "Service.Spot"))
	FGameplayTag SpotTag;

	/** Shown by a guide ("the observation lounge"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service")
	FText SpotName;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};

/** A spot placed on its own. */
UCLASS(Blueprintable)
class SERVICEAUTOMATA_API AServiceSpot : public AActor
{
	GENERATED_BODY()

public:
	AServiceSpot();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Service")
	TObjectPtr<UServiceSpotComponent> Spot;

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<UArrowComponent> Arrow;
#endif
};
