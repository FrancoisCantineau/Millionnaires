#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "Map/Events/IncidentManager.h"
#include "GravityGeneratorPanel.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/**
 * The gravity generator of one or more zones. While a gravity incident reaches its zones its
 * status light blinks orange; interacting with it restarts the generator: every Incident.Gravity
 * of those zones (and their sub-zones) is resolved and gravity slams back.
 *
 * Put it somewhere that is itself in the weightless zone: reaching it while floating is the
 * mission. Texts: ZeroGravity.Panel.Repair / ZeroGravity.Panel.Running (Project Settings > Game Texts).
 */
UCLASS()
class ZEROGRAVITYSHIPWORLDBRIDGE_API AGravityGeneratorPanel : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	AGravityGeneratorPanel();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gravity")
	TObjectPtr<UStaticMeshComponent> PanelMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gravity")
	TObjectPtr<UPointLightComponent> StatusLight;

	/** Zones fed by this generator (sub-zones included). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gravity")
	FGameplayTagContainer Zones;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gravity")
	FLinearColor FailingColor = FLinearColor(1.f, 0.45f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gravity")
	FLinearColor RunningColor = FLinearColor(0.1f, 0.6f, 1.f);

	/** Resolves the gravity incidents of Zones. False if there was nothing to repair. */
	UFUNCTION(BlueprintCallable, Category = "Gravity")
	bool Repair();

	/** True while a gravity incident reaches one of Zones. */
	UFUNCTION(BlueprintPure, Category = "Gravity")
	bool IsFailing() const;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

	/** Fired after a repair, for the restart sound, sparks, a line on the intercom. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Gravity")
	void OnRepaired(AActor* Interactor);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void RefreshStatus();

	UFUNCTION()
	void HandleIncidentChanged(FShipIncident Incident);

	UIncidentManager* GetIncidentManager() const;

	float BaseLightIntensity = 20.f;
};
