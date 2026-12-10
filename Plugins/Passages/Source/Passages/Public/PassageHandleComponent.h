#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "InteractionInterface.h"
#include "PassageHandleComponent.generated.h"

/**
 * An invisible box the player looks at and uses on a passage: an elevator button, a bulkhead
 * crank, one side of a grille. Only the interaction trace (visibility channel) sees it.
 * Its owner (an APassageBase) decides what it does from HandleId and Index:
 *   Elevator: "Call" (Index = landing), "Go" (Index = stop, cabin panel), "Next", "Hatch"
 *   Bulkhead: "Crank"
 *   Chute:    "Enter"
 *   Hatch:    "Front", "Back"
 * Place and size it in the Blueprint; add more (one per landing button...) as needed.
 */
UCLASS(ClassGroup = (Passages), meta = (BlueprintSpawnableComponent))
class PASSAGES_API UPassageHandleComponent : public UBoxComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	UPassageHandleComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage")
	FName HandleId;

	/** Which landing / stop for elevator buttons. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage")
	int32 Index = 0;

	/** Only answers when the player aims at this very box. Without it, looking anywhere at the
	 *  passage (a cabin wall) could show the prompt of its first handle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage")
	bool bRequireAim = true;

	/** True if the local player's view ray goes through this box. */
	UFUNCTION(BlueprintPure, Category = "Passage")
	bool IsAimedAtByLocalPlayer() const;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;
};
