#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "CreatureComponent.generated.h"

class UCreatureArchetype;
class UCreatureBrainComponent;
class ACreatureTerritoryVolume;

/**
 * Makes a pawn a creature: which archetype it is and where it lives. Add it to the creature's
 * Blueprint (any pawn or character) and set its AI Controller Class to ACreatureAIController
 * (or a Blueprint child). Instance-editable, so each placed creature can get its own territory.
 *
 * Also tags the pawn with the project's threat tag (Creature AI settings) for the ambience.
 */
UCLASS(ClassGroup = (AI), meta = (BlueprintSpawnableComponent))
class CREATUREAI_API UCreatureComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCreatureComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature")
	TObjectPtr<UCreatureArchetype> Archetype;

	/** Optional lair: the creature roams, hides and ambushes inside it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature")
	TObjectPtr<ACreatureTerritoryVolume> Territory;

	/** The brain running this creature (on its controller), if possessed by a creature controller. */
	UFUNCTION(BlueprintPure, Category = "Creature")
	UCreatureBrainComponent* GetBrain() const;

	/** Shortcut for animation Blueprints: the brain holds this state tag (Creature.State.*). */
	UFUNCTION(BlueprintPure, Category = "Creature")
	bool HasCreatureState(FGameplayTag StateTag) const;

	/** Finds the creature component of an actor (or null). */
	UFUNCTION(BlueprintPure, Category = "Creature")
	static UCreatureComponent* FindCreatureComponent(const AActor* Actor);

protected:
	virtual void BeginPlay() override;
};
