#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "SabotageClue.generated.h"

class UStaticMeshComponent;

/**
 * Evidence left by an act: a cut cable, a cigar stub, an officer's button. Examining it reveals a
 * trait of the culprit. Spawned by the site (subclass it for a mesh, a decal, a sound).
 */
UCLASS(Blueprintable, meta = (DisplayName = "Sabotage Clue"))
class SABOTAGE_API ASabotageClue : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	ASabotageClue();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Clue")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(BlueprintReadOnly, Category = "Clue")
	FName ClueId;

	UPROPERTY(BlueprintReadOnly, Category = "Clue")
	FGameplayTag Trait;

	UPROPERTY(BlueprintReadOnly, Category = "Clue")
	FText Title;

	UPROPERTY(BlueprintReadOnly, Category = "Clue")
	FText Description;

	/** Removed once examined (taken as evidence). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clue")
	bool bTakenWhenExamined = true;

	/** Set by the site right after spawning. */
	void Setup(FName InClueId, const FGameplayTag& InTrait);

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	/** Blueprint hook (show the description in a widget, play a sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Clue")
	void OnExamined(AActor* Examiner);
};
