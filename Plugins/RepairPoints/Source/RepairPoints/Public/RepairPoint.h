#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RepairPoint.generated.h"

class UPointLightComponent;
class URepairPointComponent;
class UStaticMeshComponent;

/**
 * A ready-made thing to repair: a mesh, a status light (red and blinking = broken, amber = being
 * repaired, amber and blinking faster and faster = holds for now, green = fine) and the repair point. Set the mesh, the repair settings on the component,
 * and it works without a Blueprint.
 */
UCLASS(Blueprintable)
class REPAIRPOINTS_API ARepairPoint : public AActor
{
	GENERATED_BODY()

public:
	ARepairPoint();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Repair")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Repair")
	TObjectPtr<UPointLightComponent> StatusLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Repair")
	TObjectPtr<URepairPointComponent> Repair;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Repair|Light")
	FLinearColor BrokenColor = FLinearColor(1.f, 0.05f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Repair|Light")
	FLinearColor WorkingColor = FLinearColor(1.f, 0.55f, 0.05f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Repair|Light")
	FLinearColor FineColor = FLinearColor(0.1f, 1.f, 0.2f);

	/** Brightness of the light when lit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Repair|Light", meta = (ClampMin = "0.0"))
	float LightIntensity = 20.f;

	/** Blinks per second while broken. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Repair|Light", meta = (ClampMin = "0.0"))
	float BlinkRate = 1.f;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleBrokenChanged(bool bBroken);

	UFUNCTION()
	void HandleHeldChanged(bool bHeld);

	UFUNCTION()
	void HandleProgress(bool bRepairing, float Progress01);

	void RefreshLight();

	/** Moves forward with the blink rate, so that changing the rate does not make the light jump. */
	float BlinkPhase = 0.f;
};
