#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "Map/Events/IncidentManager.h"
#include "ShipPowerPanel.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/**
 * A power panel of the ship (station control post, deck breaker...). It can start the level
 * with a power cut in its zones (an Incident.Power through UIncidentManager: lamps go to
 * emergency, the metro line is held, doors follow their power-cut rule), and interacting with it
 * repairs the cut: every power incident of those zones is resolved.
 *
 * A status light on the panel is red while the cut lasts and green once repaired.
 */
UCLASS()
class SHIPWORLD_API AShipPowerPanel : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	AShipPowerPanel();

	/** Cuts the power in every zone of Zones (does nothing in a zone already cut). */
	UFUNCTION(BlueprintCallable, Category = "Power")
	void CutPower();

	/** Resolves the power incidents of Zones. Returns false if there was nothing to repair. */
	UFUNCTION(BlueprintCallable, Category = "Power")
	bool Repair();

	UFUNCTION(BlueprintPure, Category = "Power")
	bool IsPowerCut() const;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

	/** Fired after a repair, for sound / sparks / dialogue in Blueprint. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Power")
	void OnRepaired(AActor* Interactor);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Power")
	TObjectPtr<UStaticMeshComponent> PanelMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Power")
	TObjectPtr<UPointLightComponent> StatusLight;

	/** Zones this panel feeds (hierarchical, like lamps: Zone.Quarter.Station reaches Zone.Quarter.Station.*). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power")
	FGameplayTagContainer Zones;

	/** Starts the game with the power of Zones cut (once: a repaired cut stays repaired after a load). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power")
	bool bCutPowerOnBeginPlay = false;

	/** Delay before the cut, so lamps, lines and doors have subscribed to the incident manager. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power", meta = (ClampMin = "0.0", EditCondition = "bCutPowerOnBeginPlay"))
	float CutDelay = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power")
	FText RepairPrompt;

	/** Shown while something else keeps the zone dark (a fire, a growth): the breakers trip again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power")
	FText BlockedPrompt;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power")
	FText PoweredPrompt;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power")
	FLinearColor CutColor = FLinearColor(1.f, 0.05f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power")
	FLinearColor PoweredColor = FLinearColor(0.1f, 1.f, 0.2f);

private:
	void RefreshStatus();

	UFUNCTION()
	void HandleIncidentChanged(FShipIncident Incident);

	UIncidentManager* GetIncidentManager() const;

	void CutPowerAtStart();

	FTimerHandle CutTimer;
};
