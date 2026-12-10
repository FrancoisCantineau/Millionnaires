#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "SurvivorIntercom.generated.h"

class USoundBase;
class UStaticMeshComponent;
class USurvivorComponent;

/**
 * The intercom (or the door to knock on) of a survivor's hideout: talking here talks to the
 * survivor inside, its voice comes out of here. Place it next to the hideout door.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Survivor Intercom"))
class SURVIVORS_API ASurvivorIntercom : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	ASurvivorIntercom();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Intercom")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** The survivor's actor... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intercom")
	TSoftObjectPtr<AActor> Survivor;

	/** ...or its id (when the survivor is spawned at runtime). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intercom")
	FName SurvivorId;

	/** Buzzer or knocking, played here at each use. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intercom")
	TObjectPtr<USoundBase> CallSound;

	/** A door to knock on rather than an intercom (changes the prompt, works without power). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intercom")
	bool bIsDoor = false;

	/** Zone of the intercom, for bridges that cut its power (Zone.Quarter.Deck2...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intercom")
	FGameplayTag Zone;

	/** Mains power (set by a bridge). An intercom without power is dead: knock on the door instead. */
	UFUNCTION(BlueprintCallable, Category = "Intercom")
	void SetMainsPower(bool bPowered);

	UFUNCTION(BlueprintPure, Category = "Intercom")
	bool IsWorking() const { return bIsDoor || bHasPower; }

	UFUNCTION(BlueprintPure, Category = "Intercom")
	USurvivorComponent* FindSurvivor() const;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	/** Blueprint hook: screen and lights off / on. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Intercom")
	void OnPowerChanged(bool bPowered);

private:
	bool bHasPower = true;
};
