#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "HydroponicsTypes.h"
#include "InteractionInterface.h"
#include "HydroponicBed.generated.h"

class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * One bed of a farm, placed by hand: the tray, the plants (scaled with their growth) and the grow
 * light. Interact picks it when ripe, clears it when dead; the prompt says how it is doing.
 * The farm lives in UHydroponicsSubsystem: this only shows bed number Bed Index of Zone.
 */
UCLASS(Blueprintable)
class HYDROPONICS_API AHydroponicBed : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	AHydroponicBed();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hydroponics")
	TObjectPtr<UStaticMeshComponent> Tray;

	/** The plants. Its scale in the editor is the size of a ripe bed. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hydroponics")
	TObjectPtr<UStaticMeshComponent> Plants;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hydroponics")
	TObjectPtr<UPointLightComponent> GrowLight;

	/** Zone of the farm (Project Settings > Hydroponics > Farms). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics")
	FGameplayTag Zone;

	/** Which bed of the farm this is, from 0. Each placed bed has its own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics", meta = (ClampMin = "0"))
	int32 BedIndex = 0;

	/** Mesh of the plants per crop id. Without one, the mesh of Plants is kept. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics|Look")
	TMap<FName, TObjectPtr<UStaticMesh>> CropMeshes;

	/** Mesh of dead plants. Empty = the same, laid low. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics|Look")
	TObjectPtr<UStaticMesh> DeadMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics|Look", meta = (ClampMin = "0.0"))
	float LightIntensity = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydroponics|Look")
	FLinearColor LightColor = FLinearColor(0.75f, 0.35f, 1.f);

	/** After each change: materials, particles, sounds in Blueprint. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Hydroponics")
	void OnBedShown(const FHydroBed& Bed, bool bLit);

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleFarmChanged(FGameplayTag ChangedZone);

	void Refresh();

	FVector RipeScale = FVector::OneVector;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> DefaultMesh;
};
