#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionInterface.h"
#include "ApexLureLamp.generated.h"

class UApexLureComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 * A work lamp on its own battery, switched on and off by hand: light it, walk away in the dark, and
 * the creature goes there first. It dims as it is drunk and dies when empty. Works during a power cut.
 * Placeholder look: an engine cylinder; make a Blueprint child for the real one.
 * Texts: ApexCreature.Lamp.On / .Off / .Empty (Project Settings > Game Texts).
 */
UCLASS()
class APEXCREATURE_API AApexLureLamp : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	AApexLureLamp();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamp")
	bool bStartOn = false;

	/** Intensity of the light at full charge (component units). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamp", meta = (ClampMin = "0.0"))
	float FullIntensity = 4000.f;

	UFUNCTION(BlueprintCallable, Category = "Lamp")
	void SetOn(bool bNewOn);

	UFUNCTION(BlueprintPure, Category = "Lamp")
	bool IsOn() const { return bOn; }

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lamp")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lamp")
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lamp")
	TObjectPtr<UApexLureComponent> Lure;

private:
	UFUNCTION()
	void HandleDrained(float ChargeLeft);

	void Refresh();

	bool bOn = false;
};
